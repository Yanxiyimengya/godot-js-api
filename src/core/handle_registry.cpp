#include "core/handle_registry.h"

#include <utility>

namespace gdjs {

void HandleRegistry::attach(TrackedJSHandle *handle, ::JSContext *raw_ctx, JSValueConst val) {
    if (!handle || !raw_ctx) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (handle->attached_) {
        unlink(handle);
        if (!handle->invalidated_) {
            JS_FreeValue(raw_ctx, handle->val_);
        }
    }

    handle->val_ = JS_DupValue(raw_ctx, val);
    handle->invalidated_ = JS_IsUndefined(val);
    handle->attached_ = true;
    handle->prev_ = tail_;
    handle->next_ = nullptr;

    if (tail_) {
        tail_->next_ = handle;
    } else {
        head_ = handle;
    }
    tail_ = handle;
    ++count_;
}

void HandleRegistry::unlink(TrackedJSHandle *handle) {
    if (!handle || !handle->attached_) {
        return;
    }
    if (handle->prev_) {
        handle->prev_->next_ = handle->next_;
    } else {
        head_ = handle->next_;
    }
    if (handle->next_) {
        handle->next_->prev_ = handle->prev_;
    } else {
        tail_ = handle->prev_;
    }
    handle->prev_ = nullptr;
    handle->next_ = nullptr;
    handle->attached_ = false;
    if (count_ > 0) {
        --count_;
    }
}

void HandleRegistry::detach_and_free(TrackedJSHandle *handle, ::JSContext *raw_ctx) {
    if (!handle) {
        return;
    }
    JSValue to_free = JS_UNDEFINED;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (handle->attached_) {
            unlink(handle);
        }
        if (!handle->invalidated_) {
            to_free = handle->val_;
        }
        handle->val_ = JS_UNDEFINED;
        handle->invalidated_ = true;
    }
    if (!JS_IsUndefined(to_free) && raw_ctx) {
        JS_FreeValue(raw_ctx, to_free);
    }
}

void HandleRegistry::detach_and_defer(TrackedJSHandle *handle, DeferredReleaseQueue &queue) {
    if (!handle) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (!handle->invalidated_) {
        queue.enqueue_js_value(handle->val_);
    }
    unlink(handle);
    handle->val_ = JS_UNDEFINED;
    handle->invalidated_ = true;
}

void HandleRegistry::invalidate_all(::JSContext *raw_ctx) {
    std::vector<JSValue> values;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        values.reserve(count_);
        while (head_) {
            TrackedJSHandle *handle = head_;
            if (!handle->invalidated_) {
                values.push_back(handle->val_);
            }
            unlink(handle);
            handle->val_ = JS_UNDEFINED;
            handle->invalidated_ = true;
        }
    }

    if (raw_ctx) {
        for (JSValue value : values) {
            JS_FreeValue(raw_ctx, value);
        }
    }
}

void DeferredReleaseQueue::enqueue_js_value(JSValue val) {
    if (JS_IsUndefined(val) || JS_IsNull(val)) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    pending_js_values_.push_back(val);
    has_pending_.store(true, std::memory_order_release);
}

void DeferredReleaseQueue::enqueue_godot_ref(godot::Ref<godot::RefCounted> ref) {
    if (ref.is_null()) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    pending_refs_.push_back(std::move(ref));
    has_pending_.store(true, std::memory_order_release);
}

void DeferredReleaseQueue::enqueue_variant(godot::Variant v) {
    if (v.get_type() == godot::Variant::NIL) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    pending_variants_.push_back(std::move(v));
    has_pending_.store(true, std::memory_order_release);
}

void DeferredReleaseQueue::flush(::JSRuntime *raw_rt) {
    if (!has_pending_.load(std::memory_order_acquire)) {
        return;
    }
    std::vector<JSValue> js_vals;
    std::vector<godot::Ref<godot::RefCounted>> refs;
    std::vector<godot::Variant> vars;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        js_vals.swap(pending_js_values_);
        refs.swap(pending_refs_);
        vars.swap(pending_variants_);
        has_pending_.store(false, std::memory_order_release);
    }

    if (raw_rt) {
        for (JSValue v : js_vals) {
            JS_FreeValueRT(raw_rt, v);
        }
    }
    // Release Godot refs & variants outside mutex and outside QuickJS GC!
    refs.clear();
    vars.clear();
}

void DeferredReleaseQueue::flush_godot_only() {
    if (!has_pending_.load(std::memory_order_acquire)) {
        return;
    }
    std::vector<godot::Ref<godot::RefCounted>> refs;
    std::vector<godot::Variant> vars;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        pending_js_values_.clear();
        refs.swap(pending_refs_);
        vars.swap(pending_variants_);
        has_pending_.store(false, std::memory_order_release);
    }
    refs.clear();
    vars.clear();
}

} // namespace gdjs
