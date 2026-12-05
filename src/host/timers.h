#pragma once

#include <cstdint>
#include <memory>
#include <queue>
#include <unordered_map>
#include <vector>

#include <quickjs.h>

namespace gdjs {

class JSContextImpl;
class JSRuntimeImpl;

// Manages setTimeout / setInterval / clearTimeout / clearInterval for a JSRuntimeImpl.
// Driven deterministically by poll(double delta_sec) on the runtime owner thread.
class TimerManager {
public:
    TimerManager() = default;
    ~TimerManager();

    TimerManager(const TimerManager &) = delete;
    TimerManager &operator=(const TimerManager &) = delete;

    // Installs setTimeout, clearTimeout, setInterval, clearInterval on globalThis of ctx_impl.
    void install_on_context(JSContextImpl *ctx_impl);

    // Advances monotonic elapsed time and fires all due timers inside JSExecutionScope.
    // Returns the number of timer callbacks executed.
    int poll(JSRuntimeImpl &runtime, double delta_sec, int64_t max_timers, uint64_t deadline, bool allow_paused);

    // Cancels and frees all timers associated with a specific context (e.g. on context dispose).
    void cancel_context(JSContextImpl *ctx_impl);

    // Frees all remaining JSValue callbacks and arguments via JS_FreeValueRT.
    void dispose(::JSRuntime *raw_rt);

    size_t pending_count() const noexcept { return entries_.size(); }
    size_t queued_count() const noexcept { return heap_.size(); }
    int64_t get_max_pending() const noexcept { return max_pending_; }
    void set_max_pending(int64_t limit) noexcept { max_pending_ = limit; }
    double elapsed_sec() const noexcept { return elapsed_sec_; }

private:
    struct TimerEntry {
        uint32_t id = 0;
        double due_time_sec = 0.0;
        double interval_sec = 0.0;
        bool is_interval = false;
        uint64_t scheduled_epoch = 0;
        uint64_t sequence = 0;
        std::weak_ptr<JSContextImpl> ctx_impl;
        JSValue callback = JS_UNDEFINED;
        std::vector<JSValue> args;
    };

    struct HeapNode {
        double due_time_sec = 0.0;
        uint64_t sequence = 0;
        uint32_t id = 0;
    };

    struct HeapNodeGreater {
        bool operator()(const HeapNode &a, const HeapNode &b) const noexcept {
            if (a.due_time_sec != b.due_time_sec) {
                return a.due_time_sec > b.due_time_sec;
            }
            return a.sequence > b.sequence;
        }
    };

    static JSValue js_set_timer(
        ::JSContext *ctx,
        JSValueConst this_val,
        int argc,
        JSValueConst *argv,
        int magic,
        void *opaque);

    static JSValue js_clear_timer(
        ::JSContext *ctx,
        JSValueConst this_val,
        int argc,
        JSValueConst *argv,
        int magic,
        void *opaque);

    uint32_t schedule_timer(
        JSContextImpl *ctx_impl,
        JSValueConst callback,
        double delay_ms,
        bool is_interval,
        int extra_argc,
        JSValueConst *extra_argv);

    void cancel_timer(uint32_t id, ::JSContext *raw_ctx);
    void compact_heap();
    void free_entry_values(TimerEntry &entry, ::JSRuntime *raw_rt);

    ::JSRuntime *raw_rt_ = nullptr;
    double elapsed_sec_ = 0.0;
    uint32_t next_id_ = 1;
    uint64_t next_sequence_ = 0;
    uint64_t poll_epoch_ = 0;
    int64_t max_pending_ = 4096;
    bool disposed_ = false;
    bool polling_ = false;

    std::unordered_map<uint32_t, std::unique_ptr<TimerEntry>> entries_;
    std::priority_queue<HeapNode, std::vector<HeapNode>, HeapNodeGreater> heap_;
};

} // namespace gdjs
