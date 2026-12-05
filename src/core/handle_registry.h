#pragma once

#include <atomic>
#include <mutex>
#include <vector>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <quickjs.h>

namespace gdjs {

class JSContextImpl;
class DeferredReleaseQueue;

// Intrusive doubly-linked list node for every C++ handle holding a duplicated JSValue.
// Guarantees deterministic JS_FreeValue before JS_FreeContext / JS_FreeRuntime.
class TrackedJSHandle {
public:
    TrackedJSHandle() = default;
    virtual ~TrackedJSHandle() = default;

    TrackedJSHandle(const TrackedJSHandle &) = delete;
    TrackedJSHandle &operator=(const TrackedJSHandle &) = delete;

    bool is_handle_valid() const noexcept { return !invalidated_.load(std::memory_order_acquire); }
    JSValueConst raw_value() const noexcept { return val_; }

protected:
    friend class HandleRegistry;

    TrackedJSHandle *prev_ = nullptr;
    TrackedJSHandle *next_ = nullptr;
    JSValue val_ = JS_UNDEFINED;
    std::atomic<bool> invalidated_{true};
    bool attached_ = false;
};

class HandleRegistry {
public:
    HandleRegistry() = default;
    ~HandleRegistry() = default;

    HandleRegistry(const HandleRegistry &) = delete;
    HandleRegistry &operator=(const HandleRegistry &) = delete;

    // Attaches handle and duplicates JSValue on raw_ctx.
    void attach(TrackedJSHandle *handle, ::JSContext *raw_ctx, JSValueConst val);

    // Detaches handle and frees JSValue on raw_ctx (must be called on owner thread).
    void detach_and_free(TrackedJSHandle *handle, ::JSContext *raw_ctx);

    // Enqueues before unlinking so invalidate_all cannot race ahead of the deferred release.
    void detach_and_defer(TrackedJSHandle *handle, DeferredReleaseQueue &queue);

    // Frees all still-attached handles and marks them invalidated before JS_FreeContext.
    void invalidate_all(::JSContext *raw_ctx);

    size_t count() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return count_;
    }

private:
    void unlink(TrackedJSHandle *handle);

    TrackedJSHandle *head_ = nullptr;
    TrackedJSHandle *tail_ = nullptr;
    size_t count_ = 0;
    mutable std::mutex mutex_;
};

// Thread-safe queue for:
// 1. Godot RefCounted / Variant objects queued inside QuickJS GC finalizers (prevents GC reentrancy).
// 2. JSValues freed from non-owner threads (flushed safely on owner thread).
class DeferredReleaseQueue {
public:
    DeferredReleaseQueue() = default;
    ~DeferredReleaseQueue() = default;

    void enqueue_js_value(JSValue val);
    void enqueue_godot_ref(godot::Ref<godot::RefCounted> ref);
    void enqueue_variant(godot::Variant v);

    // Flushes queued JSValues using raw_rt (must run on owner thread) and releases Godot refs/variants.
    void flush(::JSRuntime *raw_rt);

    // Releases only Godot refs/variants (e.g., after raw_rt is already freed).
    void flush_godot_only();

private:
    std::atomic<bool> has_pending_{false};
    std::mutex mutex_;
    std::vector<JSValue> pending_js_values_;
    std::vector<godot::Ref<godot::RefCounted>> pending_refs_;
    std::vector<godot::Variant> pending_variants_;
};

} // namespace gdjs
