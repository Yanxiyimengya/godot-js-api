#include "host/timers.h"

#include <cmath>
#include <utility>

#include "core/execution_scope.h"
#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"

namespace gdjs {

TimerManager::~TimerManager() {
    // Entries must be freed via dispose(raw_rt) before JS_FreeRuntime.
    // Clear containers without touching a potentially already-freed JSRuntime.
    entries_.clear();
    while (!heap_.empty()) {
        heap_.pop();
    }
}

void TimerManager::install_on_context(JSContextImpl *ctx_impl) {
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return;
    }

    ::JSContext *raw_ctx = ctx_impl->raw_context();
    if (!raw_ctx) {
        return;
    }

    if (ctx_impl->runtime_impl()) {
        raw_rt_ = ctx_impl->runtime_impl()->raw_runtime();
    }

    JSValue global_obj = JS_GetGlobalObject(raw_ctx);

    JSValue fn_set_timeout = JS_NewCClosure(raw_ctx, &TimerManager::js_set_timer, "setTimeout", nullptr, 2, 0, this);
    JS_SetPropertyStr(raw_ctx, global_obj, "setTimeout", fn_set_timeout);

    JSValue fn_set_interval = JS_NewCClosure(raw_ctx, &TimerManager::js_set_timer, "setInterval", nullptr, 2, 1, this);
    JS_SetPropertyStr(raw_ctx, global_obj, "setInterval", fn_set_interval);

    JSValue fn_clear_timeout = JS_NewCClosure(raw_ctx, &TimerManager::js_clear_timer, "clearTimeout", nullptr, 1, 0, this);
    JS_SetPropertyStr(raw_ctx, global_obj, "clearTimeout", fn_clear_timeout);

    JSValue fn_clear_interval = JS_NewCClosure(raw_ctx, &TimerManager::js_clear_timer, "clearInterval", nullptr, 1, 1, this);
    JS_SetPropertyStr(raw_ctx, global_obj, "clearInterval", fn_clear_interval);

    JS_FreeValue(raw_ctx, global_obj);
}

JSValue TimerManager::js_set_timer(
    ::JSContext *ctx,
    JSValueConst /*this_val*/,
    int argc,
    JSValueConst *argv,
    int magic,
    void *opaque) {
    auto *mgr = static_cast<TimerManager *>(opaque);
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!mgr || mgr->disposed_ || !ctx_impl || ctx_impl->is_disposed()) {
        return JS_UNDEFINED;
    }

    if (argc < 1 || !JS_IsFunction(ctx, argv[0])) {
        return JS_ThrowTypeError(ctx, "%s callback must be a function", magic == 0 ? "setTimeout" : "setInterval");
    }

    double delay_ms = 0.0;
    if (argc >= 2 && !JS_IsUndefined(argv[1])) {
        if (JS_ToFloat64(ctx, &delay_ms, argv[1]) < 0) {
            return JS_EXCEPTION;
        }
        if (!std::isfinite(delay_ms) || delay_ms < 0.0) {
            delay_ms = 0.0;
        }
    }

    const bool is_interval = (magic != 0);
    const int extra_argc = argc > 2 ? (argc - 2) : 0;
    JSValueConst *extra_argv = extra_argc > 0 ? (argv + 2) : nullptr;

    if (mgr->max_pending_ >= 0 && mgr->entries_.size() >= static_cast<uint64_t>(mgr->max_pending_)) {
        return JS_ThrowRangeError(ctx, "JSRuntime timer limit reached");
    }
    uint32_t id = mgr->schedule_timer(ctx_impl, argv[0], delay_ms, is_interval, extra_argc, extra_argv);
    return JS_NewUint32(ctx, id);
}

JSValue TimerManager::js_clear_timer(
    ::JSContext *ctx,
    JSValueConst /*this_val*/,
    int argc,
    JSValueConst *argv,
    int /*magic*/,
    void *opaque) {
    auto *mgr = static_cast<TimerManager *>(opaque);
    if (!mgr || mgr->disposed_ || argc < 1 || JS_IsUndefined(argv[0]) || JS_IsNull(argv[0])) {
        return JS_UNDEFINED;
    }

    uint32_t id = 0;
    if (JS_ToUint32(ctx, &id, argv[0]) < 0) {
        JSValue exc = JS_GetException(ctx);
        JS_FreeValue(ctx, exc);
        return JS_UNDEFINED;
    }

    if (id != 0) {
        mgr->cancel_timer(id, ctx);
    }
    return JS_UNDEFINED;
}

uint32_t TimerManager::schedule_timer(
    JSContextImpl *ctx_impl,
    JSValueConst callback,
    double delay_ms,
    bool is_interval,
    int extra_argc,
    JSValueConst *extra_argv) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();

    // Find an unused non-zero timer ID (handles wrap-around safely).
    uint32_t id = next_id_++;
    if (id == 0) {
        id = next_id_++;
    }
    while (entries_.find(id) != entries_.end()) {
        id = next_id_++;
        if (id == 0) {
            id = next_id_++;
        }
    }

    const double delay_sec = delay_ms / 1000.0;
    auto entry = std::make_unique<TimerEntry>();
    entry->id = id;
    entry->due_time_sec = elapsed_sec_ + delay_sec;
    entry->interval_sec = is_interval ? delay_sec : 0.0;
    entry->is_interval = is_interval;
    entry->scheduled_epoch = poll_epoch_;
    entry->sequence = ++next_sequence_;
    entry->ctx_impl = ctx_impl->shared_from_this();
    entry->callback = JS_DupValue(raw_ctx, callback);

    if (extra_argc > 0 && extra_argv != nullptr) {
        entry->args.reserve(static_cast<size_t>(extra_argc));
        for (int i = 0; i < extra_argc; ++i) {
            entry->args.push_back(JS_DupValue(raw_ctx, extra_argv[i]));
        }
    }

    HeapNode node{entry->due_time_sec, entry->sequence, entry->id};
    entries_.emplace(id, std::move(entry));
    heap_.push(node);
    return id;
}

void TimerManager::cancel_timer(uint32_t id, ::JSContext *raw_ctx) {
    auto it = entries_.find(id);
    if (it == entries_.end()) {
        return;
    }
    auto owner = it->second->ctx_impl.lock();
    if (raw_ctx && (!owner || owner->raw_context() != raw_ctx)) {
        return;
    }

    ::JSRuntime *rt = raw_ctx ? JS_GetRuntime(raw_ctx) : raw_rt_;
    if (rt) {
        free_entry_values(*it->second, rt);
    }
    entries_.erase(it);
    if (!polling_) {
        compact_heap();
    }
}

void TimerManager::compact_heap() {
    if (heap_.size() > 64 && heap_.size() / 2 > entries_.size()) {
        std::vector<HeapNode> active;
        active.reserve(entries_.size());
        for (const auto &[timer_id, entry] : entries_) {
            active.push_back({entry->due_time_sec, entry->sequence, timer_id});
        }
        heap_ = decltype(heap_)(HeapNodeGreater{}, std::move(active));
    }
}

void TimerManager::cancel_context(JSContextImpl *ctx_impl) {
    if (!ctx_impl || disposed_) {
        return;
    }

    ::JSRuntime *rt = raw_rt_;
    if (!rt && ctx_impl->runtime_impl()) {
        rt = ctx_impl->runtime_impl()->raw_runtime();
    }

    for (auto it = entries_.begin(); it != entries_.end();) {
        auto sp = it->second->ctx_impl.lock();
        if (!sp || sp.get() == ctx_impl) {
            if (rt) {
                free_entry_values(*it->second, rt);
            }
            it = entries_.erase(it);
        } else {
            ++it;
        }
    }
    if (!polling_) {
        compact_heap();
    }
}

void TimerManager::free_entry_values(TimerEntry &entry, ::JSRuntime *raw_rt) {
    if (!raw_rt) {
        entry.callback = JS_UNDEFINED;
        entry.args.clear();
        return;
    }
    if (!JS_IsUndefined(entry.callback)) {
        JS_FreeValueRT(raw_rt, entry.callback);
        entry.callback = JS_UNDEFINED;
    }
    for (JSValue &arg : entry.args) {
        JS_FreeValueRT(raw_rt, arg);
    }
    entry.args.clear();
}

int TimerManager::poll(JSRuntimeImpl &runtime, double delta_sec, int64_t max_timers, uint64_t deadline, bool allow_paused) {
    if (disposed_) {
        return 0;
    }
    polling_ = true;

    if (delta_sec > 0.0 && std::isfinite(delta_sec)) {
        elapsed_sec_ += delta_sec;
    }

    // Increment epoch so 0-delay timers scheduled or rescheduled during this poll
    // do not fire recursively within the same poll() invocation.
    const uint64_t current_epoch = ++poll_epoch_;
    const double now = elapsed_sec_;
    int fired_count = 0;

    // Collect deferred nodes (scheduled in current_epoch with due_time_sec <= now)
    // to re-push after this poll completes.
    std::vector<HeapNode> deferred_nodes;

    while (!disposed_ && !heap_.empty() && (max_timers < 0 || fired_count < max_timers) &&
           runtime.can_run_scheduled(deadline, allow_paused)) {
        const HeapNode top = heap_.top();
        if (top.due_time_sec > now) {
            break;
        }
        heap_.pop();

        auto it = entries_.find(top.id);
        if (it == entries_.end()) {
            // Cancelled / stale heap node.
            continue;
        }

        TimerEntry *entry = it->second.get();
        if (entry->sequence != top.sequence) {
            // Outdated heap node for a rescheduled interval.
            continue;
        }

        if (entry->scheduled_epoch == current_epoch) {
            // Scheduled or rescheduled during this poll tick: defer until next poll().
            deferred_nodes.push_back(top);
            continue;
        }

        auto ctx_sp = entry->ctx_impl.lock();
        if (!ctx_sp || ctx_sp->is_disposed()) {
            if (raw_rt_) {
                free_entry_values(*entry, raw_rt_);
            }
            entries_.erase(it);
            continue;
        }

        const auto &rt_impl = ctx_sp->runtime_impl();
        if (!rt_impl || rt_impl->is_disposed() || rt_impl->is_tainted()) {
            // Stop firing timers if the runtime is disposed or tainted.
            deferred_nodes.push_back(top);
            break;
        }

        ::JSContext *raw_ctx = ctx_sp->raw_context();
        ::JSRuntime *raw_rt = rt_impl->raw_runtime();
        const uint32_t timer_id = entry->id;
        const bool is_interval = entry->is_interval;
        const double interval_sec = entry->interval_sec;

        // Duplicate callback and arguments so the callback can safely clearInterval/clearTimeout itself.
        JSValue cb = JS_DupValue(raw_ctx, entry->callback);
        std::vector<JSValue> call_args;
        call_args.reserve(entry->args.size());
        for (JSValueConst arg : entry->args) {
            call_args.push_back(JS_DupValue(raw_ctx, arg));
        }

        // Remove one-shot timer before invoking callback.
        if (!is_interval) {
            free_entry_values(*entry, raw_rt);
            entries_.erase(it);
        }

        JSExecutionScope scope(rt_impl, true);
        JSValue ret = JS_Call(raw_ctx, cb, JS_UNDEFINED, static_cast<int>(call_args.size()),
                              call_args.empty() ? nullptr : call_args.data());
        ++fired_count;

        if (JS_IsException(ret)) {
            godot::Ref<godot::JSError> err = extract_js_error(raw_ctx, godot::JSError::RUNTIME_ERROR, scope.did_time_out());
            if (err.is_valid() &&
                (err->get_code() == godot::JSError::MEMORY_ERROR || err->get_code() == godot::JSError::TIMEOUT_ERROR)) {
                rt_impl->mark_tainted();
            }
            if (!ctx_sp->is_disposed()) {
                ctx_sp->emit_error(err);
            }
        }
        JS_FreeValue(raw_ctx, ret);
        for (JSValue arg : call_args) {
            JS_FreeValueRT(raw_rt, arg);
        }
        JS_FreeValueRT(raw_rt, cb);

        if (is_interval && !disposed_ && !rt_impl->is_disposed()) {
            auto re_it = entries_.find(timer_id);
            if (re_it != entries_.end()) {
                if (ctx_sp->is_disposed() || rt_impl->is_tainted()) {
                    free_entry_values(*re_it->second, raw_rt);
                    entries_.erase(re_it);
                } else {
                    TimerEntry *re_entry = re_it->second.get();
                    re_entry->due_time_sec = elapsed_sec_ + interval_sec;
                    re_entry->scheduled_epoch = current_epoch;
                    re_entry->sequence = ++next_sequence_;
                    heap_.push(HeapNode{re_entry->due_time_sec, re_entry->sequence, re_entry->id});
                }
            }
        }
    }

    if (!disposed_) {
        for (const HeapNode &node : deferred_nodes) {
            heap_.push(node);
        }
        compact_heap();
    }

    polling_ = false;
    return fired_count;
}

void TimerManager::dispose(::JSRuntime *raw_rt) {
    if (disposed_) {
        return;
    }
    disposed_ = true;

    ::JSRuntime *rt = raw_rt ? raw_rt : raw_rt_;
    for (auto &kv : entries_) {
        if (rt && kv.second) {
            free_entry_values(*kv.second, rt);
        }
    }
    entries_.clear();
    while (!heap_.empty()) {
        heap_.pop();
    }
    raw_rt_ = nullptr;
}

} // namespace gdjs
