#include "core/js_runtime.h"

#include <algorithm>
#include <limits>

#include <quickjs-libc.h>

#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/core/class_db.hpp>

#include "builtins/builtin_types.h"
#include "core/js_context.h"
#include "host/timers.h"
#include "interop/callable_bridge.h"
#include "interop/js_class_builder.h"
#include "interop/native_value.h"
#include "interop/object_wrapper.h"
#include "modules/synthetic_module.h"

namespace gdjs {

JSRuntimeImpl::JSRuntimeImpl(godot::JSRuntime *owner_godot_obj, bool exclusive)
    : owner_godot_obj_(owner_godot_obj),
      timer_manager_(std::make_unique<TimerManager>()),
      exclusive_(exclusive) {
    raw_rt_ = JS_NewRuntime();
    if (!raw_rt_) {
        dispose_requested_.store(true, std::memory_order_release);
        finalized_ = true;
        return;
    }

    JS_SetRuntimeOpaque(raw_rt_, this);
    js_std_init_handlers(raw_rt_);
    JS_SetMemoryLimit(raw_rt_, static_cast<size_t>(memory_limit_bytes_));
    JS_SetMaxStackSize(raw_rt_, static_cast<size_t>(max_stack_size_bytes_));
    JS_SetInterruptHandler(raw_rt_, &JSRuntimeImpl::interrupt_handler, this);
    JS_SetHostPromiseRejectionTracker(raw_rt_, &JSRuntimeImpl::promise_rejection_tracker, this);

    // Allocate all runtime-scoped JSClassIDs once.
    JS_NewClassID(raw_rt_, &class_ids_.godot_object);
    JS_NewClassID(raw_rt_, &class_ids_.custom_class);
    JS_NewClassID(raw_rt_, &class_ids_.callable_data);
    JS_NewClassID(raw_rt_, &class_ids_.synthetic_module_private);
    JS_NewClassID(raw_rt_, &class_ids_.native_value);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_vector2);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_vector2i);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_vector3);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_vector3i);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_vector4);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_vector4i);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_color);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_rect2);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_rect2i);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_quaternion);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_basis);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_transform2d);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_transform3d);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_plane);
    JS_NewClassID(raw_rt_, &class_ids_.builtin_aabb);

    // Register class definitions & module loader on the runtime.
    builtins::register_classes_on_runtime(raw_rt_, class_ids_);
    register_callable_class_on_runtime(raw_rt_, class_ids_);
    register_native_value_class(raw_rt_, class_ids_.native_value);
    register_object_wrapper_class_on_runtime(raw_rt_, class_ids_);
    register_custom_class_on_runtime(raw_rt_, class_ids_);
    register_module_system_on_runtime(raw_rt_, this, class_ids_);
}

JSRuntimeImpl::~JSRuntimeImpl() {
    dispose();
}

int JSRuntimeImpl::interrupt_handler(::JSContext * /*ctx*/, void *opaque) {
    auto *self = static_cast<JSRuntimeImpl *>(opaque);
    if (!self) {
        return 0;
    }
    if (self->is_disposed()) {
        return 1;
    }
    if (self->budget_.deadline_usec == 0) {
        return 0;
    }
    if (godot::Time::get_singleton()) {
        uint64_t now = godot::Time::get_singleton()->get_ticks_usec();
        if (now >= self->budget_.deadline_usec) {
            self->budget_.timed_out = true;
            self->tainted_ = true;
            return 1;
        }
    }
    return 0;
}

void JSRuntimeImpl::promise_rejection_tracker(
    ::JSContext *ctx,
    JSValueConst /*promise*/,
    JSValueConst reason,
    bool is_handled,
    void * /*opaque*/) {
    if (is_handled || !ctx) {
        return;
    }
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl) {
        return;
    }
    godot::Ref<godot::JSError> err = js_value_to_error(ctx, reason, godot::JSError::RUNTIME_ERROR);
    ctx_impl->emit_error(err);
}

void JSRuntimeImpl::set_memory_limit_bytes(int64_t limit) {
    if (!thread_guard_.is_owner_thread() || is_disposed() || !raw_rt_) {
        return;
    }
    memory_limit_bytes_ = limit < 0 ? 0 : limit;
    JS_SetMemoryLimit(raw_rt_, memory_limit_bytes_ == 0 ? static_cast<size_t>(-1) : static_cast<size_t>(memory_limit_bytes_));
}

void JSRuntimeImpl::set_max_stack_size_bytes(int64_t limit) {
    if (!thread_guard_.is_owner_thread() || is_disposed() || !raw_rt_) {
        return;
    }
    max_stack_size_bytes_ = limit < 0 ? 0 : limit;
    JS_SetMaxStackSize(raw_rt_, static_cast<size_t>(max_stack_size_bytes_));
}

void JSRuntimeImpl::register_context(const std::shared_ptr<JSContextImpl> &ctx_impl) {
    contexts_.push_back(ctx_impl);
}

void JSRuntimeImpl::unregister_context(JSContextImpl *ctx_impl) {
    contexts_.erase(
        std::remove_if(contexts_.begin(), contexts_.end(), [ctx_impl](const std::weak_ptr<JSContextImpl> &w) {
            auto sp = w.lock();
            return !sp || sp.get() == ctx_impl;
        }),
        contexts_.end());
}

void JSRuntimeImpl::schedule_context_dispose(std::shared_ptr<JSContextImpl> ctx_impl) {
    if (!ctx_impl) {
        return;
    }
    std::lock_guard<std::mutex> lock(pending_dispose_mutex_);
    if (accepting_context_disposals_) {
        pending_dispose_contexts_.push_back(std::move(ctx_impl));
    }
}

void JSRuntimeImpl::flush_pending_disposals() {
    if (!thread_guard_.is_owner_thread() || budget_.entry_depth > 0 || processing_disposals_) {
        return;
    }
    processing_disposals_ = true;
    std::vector<std::shared_ptr<JSContextImpl>> to_dispose;
    {
        std::lock_guard<std::mutex> lock(pending_dispose_mutex_);
        to_dispose.swap(pending_dispose_contexts_);
    }
    for (auto &ctx_impl : to_dispose) {
        if (ctx_impl) {
            ctx_impl->finalize_dispose();
        }
    }
    if (dispose_requested_.load(std::memory_order_acquire) && !finalized_) {
        finalize_dispose();
    }
    processing_disposals_ = false;
}

uint64_t JSRuntimeImpl::ticks_usec() noexcept {
    auto *clock = godot::Time::get_singleton();
    return clock ? clock->get_ticks_usec() : 0;
}

uint64_t JSRuntimeImpl::deadline_after(uint64_t now, uint64_t amount, uint64_t scale) noexcept {
    const uint64_t max = std::numeric_limits<uint64_t>::max();
    return amount > (max - now) / scale ? max : now + amount * scale;
}

void JSRuntimeImpl::set_paused(bool value) {
    if (thread_guard_.is_owner_thread() && !is_disposed()) {
        paused_ = value;
    }
}

void JSRuntimeImpl::set_auto_drain_jobs(bool value) {
    if (thread_guard_.is_owner_thread() && !is_disposed()) {
        auto_drain_jobs_ = value;
    }
}

bool JSRuntimeImpl::can_auto_drain() const noexcept {
    return auto_drain_jobs_ && !bounded_poll_ && can_run_scheduled(0, false);
}

bool JSRuntimeImpl::can_run_scheduled(uint64_t deadline, bool allow_paused) const noexcept {
    return !is_disposed() && !is_tainted() && (!paused_ || allow_paused) &&
           (deadline == 0 || ticks_usec() < deadline);
}

void JSRuntimeImpl::record_execution(uint64_t elapsed_usec, bool timed_out) noexcept {
    ++execution_count_;
    execution_usec_ += elapsed_usec;
    max_execution_usec_ = std::max(max_execution_usec_, elapsed_usec);
    timeout_count_ += timed_out;
}

int JSRuntimeImpl::drain_pending_jobs(int64_t max_jobs, uint64_t deadline, bool allow_paused) {
    if (!thread_guard_.is_owner_thread() || !raw_rt_) {
        return 0;
    }

    int count = 0;
    while ((max_jobs < 0 || count < max_jobs) && can_run_scheduled(deadline, allow_paused)) {
        ::JSContext *job_ctx = nullptr;
        int res = JS_ExecutePendingJob(raw_rt_, &job_ctx);
        if (res == 0) {
            break;
        }
        ++count;
        ++jobs_executed_;
        if (res < 0) {
            if (job_ctx) {
                auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(job_ctx));
                auto err = extract_js_error(job_ctx, godot::JSError::RUNTIME_ERROR, budget_.timed_out);
                if (err->get_code() == godot::JSError::MEMORY_ERROR || err->get_code() == godot::JSError::TIMEOUT_ERROR) {
                    mark_tainted();
                }
                if (ctx_impl) {
                    ctx_impl->emit_error(err);
                }
            }
            break;
        }
    }
    return count;
}

int64_t JSRuntimeImpl::poll(double delta_sec, int64_t max_jobs, int64_t max_timers, int64_t budget_usec, bool step) {
    if (!thread_guard_.is_owner_thread() || finalized_ || budget_.entry_depth != 0 || processing_disposals_ || polling_) {
        return 0;
    }

    if (is_disposed()) {
        flush_pending_disposals();
        return 0;
    }

    polling_ = true;
    bounded_poll_ = max_jobs >= 0 || max_timers >= 0 || budget_usec > 0 || step;
    deferred_queue_.flush(raw_rt_);
    flush_pending_disposals();

    int64_t handled = 0;
    if (can_run_scheduled(0, step)) {
        // Resting timers must keep advancing even when jobs take the whole work budget.
        const uint64_t deadline = budget_usec > 0 ? deadline_after(ticks_usec(), budget_usec) : 0;
        const auto run_jobs = [&] {
            if (max_jobs != 0 && can_run_scheduled(deadline, step) && JS_IsJobPending(raw_rt_)) {
                JSExecutionScope scope(shared_from_this(), false);
                handled += drain_pending_jobs(max_jobs, deadline, step);
            }
        };
        // Alternate the first queue on bounded polls so a busy source cannot always win.
        const bool jobs_first = bounded_poll_ && jobs_first_;
        jobs_first_ = !jobs_first_;
        if (jobs_first) {
            run_jobs();
        }
        int fired = 0;
        if (can_run_scheduled(0, step)) {
            fired = timer_manager_->poll(*this, delta_sec, max_timers, deadline, step);
            timers_executed_ += fired;
            handled += fired;
        }
        if ((max_timers < 0 || fired < max_timers) && can_run_scheduled(deadline, step)) {
            for (const auto &entry : contexts_) {
                auto context = entry.lock();
                if (!context || context->is_disposed() || !context->has_capability(godot::JSRuntime::CAP_OS)) {
                    continue;
                }
                JSExecutionScope scope(shared_from_this(), false);
                ::JSContext *event_context = nullptr;
                const int events = js_std_poll_events(context->raw_context(), &event_context);
                if (events > 0) {
                    handled += events;
                    os_events_executed_ += events;
                } else if (events < 0 && event_context && JS_HasException(event_context)) {
                    auto error = extract_js_error(event_context, godot::JSError::RUNTIME_ERROR, budget_.timed_out);
                    if (error->get_code() == godot::JSError::MEMORY_ERROR ||
                        error->get_code() == godot::JSError::TIMEOUT_ERROR) {
                        mark_tainted();
                    }
                    if (auto *owner = static_cast<JSContextImpl *>(JS_GetContextOpaque(event_context))) {
                        owner->emit_error(error);
                    }
                }
                break;
            }
        }
        if (!jobs_first) {
            run_jobs();
        }
    }
    bounded_poll_ = false;
    polling_ = false;
    return handled;
}

void JSRuntimeImpl::run_gc() {
    if (!thread_guard_.is_owner_thread() || is_disposed() || !raw_rt_) {
        return;
    }
    JS_RunGC(raw_rt_);
    deferred_queue_.flush(raw_rt_);
}

godot::Dictionary JSRuntimeImpl::get_memory_usage() const {
    godot::Dictionary d;
    if (!thread_guard_.is_owner_thread() || is_disposed() || !raw_rt_) {
        return d;
    }
    JSMemoryUsage stats{};
    JS_ComputeMemoryUsage(raw_rt_, &stats);
    d["malloc_size"] = static_cast<int64_t>(stats.malloc_size);
    d["malloc_count"] = static_cast<int64_t>(stats.malloc_count);
    d["memory_used_size"] = static_cast<int64_t>(stats.memory_used_size);
    d["obj_count"] = static_cast<int64_t>(stats.obj_count);
    d["atom_count"] = static_cast<int64_t>(stats.atom_count);
    return d;
}

godot::Dictionary JSRuntimeImpl::get_execution_stats() const {
    if (!thread_guard_.is_owner_thread()) {
        return {};
    }
    godot::Dictionary stats = get_memory_usage();
    stats["paused"] = paused_;
    stats["running"] = budget_.entry_depth > 0;
    stats["tainted"] = tainted_;
    stats["context_count"] = static_cast<int64_t>(contexts_.size());
    int64_t handles = 0;
    int64_t wrappers = 0;
    int64_t modules = 0;
    int64_t signal_connections = 0;
    for (const auto &weak_context : contexts_) {
        if (auto context = weak_context.lock()) {
            handles += static_cast<int64_t>(context->handle_registry().count());
            wrappers += static_cast<int64_t>(context->object_wrapper_count());
            modules += static_cast<int64_t>(context->registered_module_count());
            signal_connections += static_cast<int64_t>(context->signal_connection_count());
        }
    }
    stats["tracked_handles"] = handles;
    stats["object_wrappers"] = wrappers;
    stats["registered_modules"] = modules;
    stats["signal_connections"] = signal_connections;
    stats["pending_timers"] = static_cast<int64_t>(timer_manager_->pending_count());
    stats["timer_queue_entries"] = static_cast<int64_t>(timer_manager_->queued_count());
    stats["has_pending_jobs"] = !is_disposed() && raw_rt_ && JS_IsJobPending(raw_rt_);
    stats["execution_count"] = static_cast<int64_t>(execution_count_);
    stats["execution_usec"] = static_cast<int64_t>(execution_usec_);
    stats["max_execution_usec"] = static_cast<int64_t>(max_execution_usec_);
    stats["timeout_count"] = static_cast<int64_t>(timeout_count_);
    stats["jobs_executed"] = static_cast<int64_t>(jobs_executed_);
    stats["timers_executed"] = static_cast<int64_t>(timers_executed_);
    stats["os_events_executed"] = static_cast<int64_t>(os_events_executed_);
    return stats;
}

void JSRuntimeImpl::dispose() {
    dispose_requested_.store(true, std::memory_order_release);
    if (!thread_guard_.is_owner_thread() || finalized_ || budget_.entry_depth > 0 || processing_disposals_) {
        return;
    }
    finalize_dispose();
}

void JSRuntimeImpl::finalize_dispose() {
    if (finalized_) {
        return;
    }
    if (!thread_guard_.is_owner_thread()) {
        ERR_PRINT("JSRuntimeImpl::finalize_dispose called on non-owner thread; cannot safely free QuickJS runtime.");
        return;
    }
    dispose_requested_.store(true, std::memory_order_release);
    finalized_ = true;

    if (timer_manager_ && raw_rt_) {
        timer_manager_->dispose(raw_rt_);
    }

    std::vector<std::shared_ptr<JSContextImpl>> pending;
    {
        std::lock_guard<std::mutex> lock(pending_dispose_mutex_);
        accepting_context_disposals_ = false;
        pending.swap(pending_dispose_contexts_);
        for (const auto &weak_context : contexts_) {
            if (auto context = weak_context.lock()) {
                pending.push_back(std::move(context));
            }
        }
        contexts_.clear();
    }
    for (const auto &ctx_impl : pending) {
        ctx_impl->finalize_dispose();
    }

    if (raw_rt_) {
        deferred_queue_.flush(raw_rt_);
        js_std_free_handlers(raw_rt_);
        JS_FreeRuntime(raw_rt_);
        raw_rt_ = nullptr;
    }
    deferred_queue_.flush_godot_only();
    module_loader_.unref();
}

void JSRuntimeImpl::emit_console_log(const godot::StringName &level, const godot::String &msg, godot::JSContext *ctx_obj) {
    if (owner_godot_obj_) {
        owner_godot_obj_->emit_signal("console_logged", level, msg, ctx_obj);
    }
}

} // namespace gdjs

namespace godot {

JSRuntime::JSRuntime() : JSRuntime(false) {}

JSRuntime::JSRuntime(bool p_exclusive) {
    impl_ = std::make_shared<gdjs::JSRuntimeImpl>(this, p_exclusive);
}

JSRuntime::~JSRuntime() {
    if (impl_) {
        impl_->clear_owner_pointer();
        impl_->dispose();
    }
}

Ref<JSRuntime> JSRuntime::create_exclusive() {
    Ref<JSRuntime> rt(memnew(JSRuntime(true)));
    return rt;
}

Ref<JSContext> JSRuntime::create_context(uint32_t p_capabilities) {
    if (!impl_ || impl_->is_disposed()) {
        ERR_PRINT("JSRuntime.create_context: Runtime is disposed.");
        return Ref<JSContext>();
    }
    if (impl_->is_exclusive()) {
        ERR_PRINT("JSRuntime.create_context: Cannot create additional contexts on an exclusive runtime.");
        return Ref<JSContext>();
    }
    if (!impl_->thread_guard().is_owner_thread()) {
        ERR_PRINT("JSRuntime.create_context: Called from non-owner thread.");
        return Ref<JSContext>();
    }
    return JSContext::create_with_runtime(Ref<JSRuntime>(this), p_capabilities);
}

int64_t JSRuntime::get_memory_limit_bytes() const { return impl_ ? impl_->memory_limit_bytes() : 0; }
void JSRuntime::set_memory_limit_bytes(int64_t p_limit) { if (impl_) impl_->set_memory_limit_bytes(p_limit); }
int64_t JSRuntime::get_max_stack_size_bytes() const { return impl_ ? impl_->max_stack_size_bytes() : 0; }
void JSRuntime::set_max_stack_size_bytes(int64_t p_limit) { if (impl_) impl_->set_max_stack_size_bytes(p_limit); }
int64_t JSRuntime::get_execution_timeout_ms() const { return impl_ ? impl_->execution_timeout_ms() : 0; }
void JSRuntime::set_execution_timeout_ms(int64_t p_ms) { if (impl_) impl_->set_execution_timeout_ms(p_ms); }
Ref<RefCounted> JSRuntime::get_module_loader() const { return impl_ ? impl_->get_module_loader() : Ref<RefCounted>(); }
void JSRuntime::set_module_loader(const Ref<RefCounted> &p_loader) { if (impl_) impl_->set_module_loader(p_loader); }
int64_t JSRuntime::poll(double delta_sec, int64_t max_jobs, int64_t max_timers, int64_t budget_usec) {
    auto runtime = impl_;
    return runtime ? runtime->poll(delta_sec, max_jobs, max_timers, budget_usec, false) : 0;
}

int64_t JSRuntime::step(double delta_sec, int64_t max_jobs, int64_t max_timers, int64_t budget_usec) {
    auto runtime = impl_;
    return runtime ? runtime->poll(delta_sec, std::max<int64_t>(0, max_jobs), std::max<int64_t>(0, max_timers), budget_usec, true) : 0;
}

void JSRuntime::pause() { if (impl_) impl_->set_paused(true); }
void JSRuntime::resume() { if (impl_) impl_->set_paused(false); }
bool JSRuntime::is_paused() const { return impl_ && impl_->thread_guard().is_owner_thread() && impl_->is_paused(); }
bool JSRuntime::get_auto_drain_jobs() const {
    return impl_ && impl_->thread_guard().is_owner_thread() && impl_->get_auto_drain_jobs();
}
void JSRuntime::set_auto_drain_jobs(bool value) { if (impl_) impl_->set_auto_drain_jobs(value); }
Dictionary JSRuntime::get_execution_stats() const { return impl_ ? impl_->get_execution_stats() : Dictionary(); }
int64_t JSRuntime::get_max_pending_timers() const {
    return impl_ && impl_->thread_guard().is_owner_thread() ? impl_->timer_manager().get_max_pending() : 0;
}
void JSRuntime::set_max_pending_timers(int64_t value) {
    if (impl_ && impl_->thread_guard().is_owner_thread() && !impl_->is_disposed()) {
        impl_->timer_manager().set_max_pending(std::max<int64_t>(-1, value));
    }
}

void JSRuntime::run_gc() {
    if (auto runtime = impl_) {
        runtime->run_gc();
    }
}
Dictionary JSRuntime::get_memory_usage() const { return impl_ ? impl_->get_memory_usage() : Dictionary(); }
bool JSRuntime::is_tainted() const { return impl_ ? impl_->is_tainted() : true; }
bool JSRuntime::is_disposed() const { return !impl_ || impl_->is_disposed(); }
void JSRuntime::dispose() { if (impl_) impl_->dispose(); }
int64_t JSRuntime::get_owner_thread_id() const { return impl_ ? impl_->thread_guard().get_owner_godot_thread_id() : 0; }

void JSRuntime::_bind_methods() {
    ClassDB::bind_method(D_METHOD("create_context", "capabilities"), &JSRuntime::create_context, DEFVAL(static_cast<uint32_t>(CAP_DEFAULT)));
    ClassDB::bind_method(D_METHOD("poll", "delta_sec", "max_jobs", "max_timers", "budget_usec"),
                         &JSRuntime::poll, DEFVAL(0.0), DEFVAL(-1), DEFVAL(-1), DEFVAL(0));
    ClassDB::bind_method(D_METHOD("step", "delta_sec", "max_jobs", "max_timers", "budget_usec"),
                         &JSRuntime::step, DEFVAL(0.0), DEFVAL(1), DEFVAL(1), DEFVAL(2000));
    ClassDB::bind_method(D_METHOD("pause"), &JSRuntime::pause);
    ClassDB::bind_method(D_METHOD("resume"), &JSRuntime::resume);
    ClassDB::bind_method(D_METHOD("is_paused"), &JSRuntime::is_paused);
    ClassDB::bind_method(D_METHOD("get_execution_stats"), &JSRuntime::get_execution_stats);
    ClassDB::bind_method(D_METHOD("get_auto_drain_jobs"), &JSRuntime::get_auto_drain_jobs);
    ClassDB::bind_method(D_METHOD("set_auto_drain_jobs", "enabled"), &JSRuntime::set_auto_drain_jobs);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "auto_drain_jobs"), "set_auto_drain_jobs", "get_auto_drain_jobs");
    ClassDB::bind_method(D_METHOD("get_max_pending_timers"), &JSRuntime::get_max_pending_timers);
    ClassDB::bind_method(D_METHOD("set_max_pending_timers", "limit"), &JSRuntime::set_max_pending_timers);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "max_pending_timers"), "set_max_pending_timers", "get_max_pending_timers");
    ClassDB::bind_method(D_METHOD("run_gc"), &JSRuntime::run_gc);
    ClassDB::bind_method(D_METHOD("get_memory_usage"), &JSRuntime::get_memory_usage);
    ClassDB::bind_method(D_METHOD("is_tainted"), &JSRuntime::is_tainted);
    ClassDB::bind_method(D_METHOD("is_disposed"), &JSRuntime::is_disposed);
    ClassDB::bind_method(D_METHOD("dispose"), &JSRuntime::dispose);
    ClassDB::bind_method(D_METHOD("get_owner_thread_id"), &JSRuntime::get_owner_thread_id);

    ClassDB::bind_method(D_METHOD("get_memory_limit_bytes"), &JSRuntime::get_memory_limit_bytes);
    ClassDB::bind_method(D_METHOD("set_memory_limit_bytes", "limit"), &JSRuntime::set_memory_limit_bytes);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "memory_limit_bytes"), "set_memory_limit_bytes", "get_memory_limit_bytes");

    ClassDB::bind_method(D_METHOD("get_max_stack_size_bytes"), &JSRuntime::get_max_stack_size_bytes);
    ClassDB::bind_method(D_METHOD("set_max_stack_size_bytes", "limit"), &JSRuntime::set_max_stack_size_bytes);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "max_stack_size_bytes"), "set_max_stack_size_bytes", "get_max_stack_size_bytes");

    ClassDB::bind_method(D_METHOD("get_execution_timeout_ms"), &JSRuntime::get_execution_timeout_ms);
    ClassDB::bind_method(D_METHOD("set_execution_timeout_ms", "ms"), &JSRuntime::set_execution_timeout_ms);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "execution_timeout_ms"), "set_execution_timeout_ms", "get_execution_timeout_ms");

    ClassDB::bind_method(D_METHOD("get_module_loader"), &JSRuntime::get_module_loader);
    ClassDB::bind_method(D_METHOD("set_module_loader", "loader"), &JSRuntime::set_module_loader);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "module_loader", PROPERTY_HINT_RESOURCE_TYPE, "JSModuleLoader"),
                 "set_module_loader", "get_module_loader");

    ADD_SIGNAL(MethodInfo("console_logged",
                          PropertyInfo(Variant::STRING_NAME, "level"),
                          PropertyInfo(Variant::STRING, "message"),
                          PropertyInfo(Variant::OBJECT, "context", PROPERTY_HINT_RESOURCE_TYPE, "JSContext")));

    BIND_BITFIELD_FLAG(CAP_TYPED_ARRAYS);
    BIND_BITFIELD_FLAG(CAP_REGEXP);
    BIND_BITFIELD_FLAG(CAP_DATE);
    BIND_BITFIELD_FLAG(CAP_BIGINT);
    BIND_BITFIELD_FLAG(CAP_TIMERS);
    BIND_BITFIELD_FLAG(CAP_CONSOLE);
    BIND_BITFIELD_FLAG(CAP_GODOT);
    BIND_BITFIELD_FLAG(CAP_OS);
    BIND_BITFIELD_FLAG(CAP_DEFAULT);
}

} // namespace godot
