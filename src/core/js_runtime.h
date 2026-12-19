#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/binder_common.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/string_name.hpp>

#include <quickjs.h>

#include "core/execution_scope.h"
#include "core/handle_registry.h"
#include "core/js_error.h"
#include "core/thread_guard.h"

namespace godot {
class JSContext;
class JSRuntime;
class JSModuleLoader;
} // namespace godot

namespace gdjs {

class JSContextImpl;
class TimerManager;

struct RuntimeClassIDs {
    JSClassID godot_object = 0;
    JSClassID custom_class = 0;
    JSClassID synthetic_module_private = 0;
    JSClassID native_value = 0;
    JSClassID builtin_vector2 = 0;
    JSClassID builtin_vector2i = 0;
    JSClassID builtin_vector3 = 0;
    JSClassID builtin_vector3i = 0;
    JSClassID builtin_vector4 = 0;
    JSClassID builtin_vector4i = 0;
    JSClassID builtin_color = 0;
    JSClassID builtin_rect2 = 0;
    JSClassID builtin_rect2i = 0;
    JSClassID builtin_quaternion = 0;
    JSClassID builtin_basis = 0;
    JSClassID builtin_transform2d = 0;
    JSClassID builtin_transform3d = 0;
    JSClassID builtin_plane = 0;
    JSClassID builtin_aabb = 0;
};

class JSRuntimeImpl : public std::enable_shared_from_this<JSRuntimeImpl> {
public:
    explicit JSRuntimeImpl(godot::JSRuntime *owner_godot_obj, bool exclusive = false);
    ~JSRuntimeImpl();

    JSRuntimeImpl(const JSRuntimeImpl &) = delete;
    JSRuntimeImpl &operator=(const JSRuntimeImpl &) = delete;

    ::JSRuntime *raw_runtime() const noexcept { return raw_rt_; }
    const ThreadGuard &thread_guard() const noexcept { return thread_guard_; }
    ExecutionBudget &budget() noexcept { return budget_; }
    DeferredReleaseQueue &deferred_queue() noexcept { return deferred_queue_; }
    RuntimeClassIDs &class_ids() noexcept { return class_ids_; }
    const RuntimeClassIDs &class_ids() const noexcept { return class_ids_; }
    TimerManager &timer_manager() noexcept { return *timer_manager_; }

    bool is_exclusive() const noexcept { return exclusive_; }
    bool is_disposed() const noexcept { return dispose_requested_.load(std::memory_order_acquire); }
    bool is_tainted() const noexcept { return tainted_; }
    void mark_tainted() noexcept { tainted_ = true; }
    bool is_paused() const noexcept { return paused_; }
    void set_paused(bool value);
    bool get_auto_drain_jobs() const noexcept { return auto_drain_jobs_; }
    void set_auto_drain_jobs(bool value);
    bool can_auto_drain() const noexcept;
    bool can_run_scheduled(uint64_t deadline, bool allow_paused) const noexcept;
    static uint64_t ticks_usec() noexcept;
    static uint64_t deadline_after(uint64_t now, uint64_t amount, uint64_t scale = 1) noexcept;
    void record_execution(uint64_t elapsed_usec, bool timed_out) noexcept;

    void schedule_context_dispose(std::shared_ptr<JSContextImpl> ctx_impl);
    void flush_pending_disposals();

    int64_t memory_limit_bytes() const noexcept { return memory_limit_bytes_; }
    void set_memory_limit_bytes(int64_t limit);

    int64_t max_stack_size_bytes() const noexcept { return max_stack_size_bytes_; }
    void set_max_stack_size_bytes(int64_t limit);

    int64_t execution_timeout_ms() const noexcept { return execution_timeout_ms_; }
    void set_execution_timeout_ms(int64_t ms) noexcept { execution_timeout_ms_ = ms < 0 ? 0 : ms; }

    godot::Ref<godot::RefCounted> get_module_loader() const { return module_loader_; }
    void set_module_loader(const godot::Ref<godot::RefCounted> &loader) { module_loader_ = loader; }

    void register_context(const std::shared_ptr<JSContextImpl> &ctx_impl);
    void unregister_context(JSContextImpl *ctx_impl);

    int drain_pending_jobs(int64_t max_jobs = -1, uint64_t deadline = 0, bool allow_paused = false);
    int64_t poll(double delta_sec, int64_t max_jobs, int64_t max_timers, int64_t budget_usec, bool step);
    void run_gc();
    godot::Dictionary get_memory_usage() const;
    godot::Dictionary get_execution_stats() const;
    void dispose();

    void emit_console_log(const godot::StringName &level, const godot::String &msg, godot::JSContext *ctx_obj);

    void clear_owner_pointer() noexcept { owner_godot_obj_ = nullptr; }
    godot::JSRuntime *owner_godot_obj() const noexcept { return owner_godot_obj_; }

private:
    static int interrupt_handler(::JSContext *ctx, void *opaque);
    static void promise_rejection_tracker(
        ::JSContext *ctx,
        JSValueConst promise,
        JSValueConst reason,
        bool is_handled,
        void *opaque);

    void finalize_dispose();

    godot::JSRuntime *owner_godot_obj_ = nullptr;
    ::JSRuntime *raw_rt_ = nullptr;
    ThreadGuard thread_guard_;
    ExecutionBudget budget_;
    DeferredReleaseQueue deferred_queue_;
    RuntimeClassIDs class_ids_;
    std::unique_ptr<TimerManager> timer_manager_;

    bool exclusive_ = false;
    std::atomic<bool> dispose_requested_{false};
    bool finalized_ = false;
    bool tainted_ = false;
    bool paused_ = false;
    bool polling_ = false;
    bool bounded_poll_ = false;
    bool auto_drain_jobs_ = true;
    bool jobs_first_ = true;
    uint64_t execution_count_ = 0;
    uint64_t execution_usec_ = 0;
    uint64_t max_execution_usec_ = 0;
    uint64_t timeout_count_ = 0;
    uint64_t jobs_executed_ = 0;
    uint64_t os_events_executed_ = 0;
    uint64_t timers_executed_ = 0;

    int64_t memory_limit_bytes_ = 32LL * 1024LL * 1024LL;
    int64_t max_stack_size_bytes_ = 512LL * 1024LL;
    int64_t execution_timeout_ms_ = 1000;

    godot::Ref<godot::RefCounted> module_loader_;
    std::vector<std::weak_ptr<JSContextImpl>> contexts_;
    std::atomic<bool> has_pending_disposals_{false};
    std::mutex pending_dispose_mutex_;
    std::vector<std::shared_ptr<JSContextImpl>> pending_dispose_contexts_;
    bool accepting_context_disposals_ = true; // Protected by pending_dispose_mutex_.
    bool processing_disposals_ = false;      // Owner thread only.
};

} // namespace gdjs

namespace godot {

class JSRuntime : public RefCounted {
    GDCLASS(JSRuntime, RefCounted)

public:
    enum Capability : uint32_t {
        CAP_TYPED_ARRAYS = 1 << 1,
        CAP_REGEXP = 1 << 2,
        CAP_DATE = 1 << 3,
        CAP_BIGINT = 1 << 4,
        CAP_TIMERS = 1 << 5,
        CAP_CONSOLE = 1 << 6,
        CAP_GODOT = 1 << 7,
        CAP_OS = 1 << 8,
        CAP_DEFAULT = CAP_TYPED_ARRAYS | CAP_REGEXP | CAP_DATE | CAP_BIGINT,
    };

    JSRuntime();
    ~JSRuntime() override;

    static Ref<JSRuntime> create_exclusive();

    Ref<JSContext> create_context(uint32_t p_capabilities = CAP_DEFAULT);

    int64_t get_memory_limit_bytes() const;
    void set_memory_limit_bytes(int64_t p_limit);

    int64_t get_max_stack_size_bytes() const;
    void set_max_stack_size_bytes(int64_t p_limit);

    int64_t get_execution_timeout_ms() const;
    void set_execution_timeout_ms(int64_t p_ms);

    Ref<RefCounted> get_module_loader() const;
    void set_module_loader(const Ref<RefCounted> &p_loader);

    int64_t poll(double p_delta_sec = 0.0, int64_t max_jobs = -1, int64_t max_timers = -1, int64_t budget_usec = 0);
    int64_t step(double p_delta_sec = 0.0, int64_t max_jobs = 1, int64_t max_timers = 1, int64_t budget_usec = 2000);
    void pause();
    void resume();
    bool is_paused() const;
    bool get_auto_drain_jobs() const;
    void set_auto_drain_jobs(bool value);
    Dictionary get_execution_stats() const;
    int64_t get_max_pending_timers() const;
    void set_max_pending_timers(int64_t value);
    void run_gc();
    Dictionary get_memory_usage() const;
    bool is_tainted() const;
    bool is_disposed() const;
    void dispose();
    int64_t get_owner_thread_id() const;

    const std::shared_ptr<gdjs::JSRuntimeImpl> &impl() const noexcept { return impl_; }

protected:
    static void _bind_methods();

private:
    explicit JSRuntime(bool p_exclusive);
    std::shared_ptr<gdjs::JSRuntimeImpl> impl_;
};

} // namespace godot

VARIANT_BITFIELD_CAST(godot::JSRuntime::Capability);
