#include "interop/callable_bridge.h"

#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/array.hpp>

#include "invoke/js_invoker.h"
#include "core/execution_scope.h"
#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/marshaller.h"

namespace gdjs {

namespace {

struct CallableDataOpaque {
    godot::Callable callable;
    JSRuntimeImpl *runtime; // Owns the QuickJS heap and outlives all of its closures.
};

void callable_data_finalizer(void *data) {
    auto *opaque = static_cast<CallableDataOpaque *>(data);
    auto *runtime = opaque->runtime;
    // Keep the last Godot reference alive until outside QuickJS GC.
    runtime->deferred_queue().enqueue_variant(godot::Variant(opaque->callable));
    opaque->~CallableDataOpaque();
    js_free_rt(runtime->raw_runtime(), opaque);
}

JSValue js_call_godot_callable(
    ::JSContext *ctx,
    JSValueConst /*this_val*/,
    int argc,
    JSValueConst *argv,
    int /*magic*/,
    void *data) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    auto *opaque = static_cast<CallableDataOpaque *>(data);
    if (!opaque || !opaque->callable.is_valid()) {
        return JS_ThrowReferenceError(ctx, "Underlying Godot Callable is invalid");
    }

    godot::Variant ret;
    if (argc == 0) {
        ret = opaque->callable.call();
    } else if (argc == 1) {
        // Packed batches normally arrive as one argument. Avoid a temporary Godot Array.
        godot::Variant arg;
        if (!Marshaller::try_js_to_variant(ctx_impl, argv[0], arg)) return JS_EXCEPTION;
        if (ctx_impl->is_disposed()) return JS_ThrowInternalError(ctx, "JSContext is disposed");
        ret = opaque->callable.call(arg);
    } else {
        godot::Array args;
        if (args.resize(argc) != godot::OK) return JS_ThrowOutOfMemory(ctx);
        for (int i = 0; i < argc; ++i) {
            if (!Marshaller::try_js_to_variant(ctx_impl, argv[i], args[i])) return JS_EXCEPTION;
        }
        if (ctx_impl->is_disposed()) return JS_ThrowInternalError(ctx, "JSContext is disposed");
        ret = opaque->callable.callv(args);
    }
    if (ret.get_type() == godot::Variant::OBJECT) {
        godot::Object *obj = ret;
        if (auto *err = godot::Object::cast_to<godot::JSError>(obj)) {
            godot::CharString msg = err->get_message().utf8();
            return JS_ThrowInternalError(ctx, "%s", msg.get_data());
        }
    }
    return Marshaller::variant_to_js(ctx_impl, ret);
}

class JSCallableCustom : public godot::CallableCustom, public TrackedJSHandle {
public:
    JSCallableCustom(const std::shared_ptr<JSContextImpl> &ctx_impl, JSValueConst fn_val)
        : ctx_impl_weak_(ctx_impl) {
        if (ctx_impl && !ctx_impl->is_disposed() && ctx_impl->check_owner_thread()) {
            ctx_impl->handle_registry().attach(this, ctx_impl->raw_context(), fn_val);
            ptr_key_ = JS_VALUE_GET_PTR(val_);
            if (ctx_impl->owner_godot_obj()) {
                owner_ctx_id_ = godot::ObjectID(ctx_impl->owner_godot_obj()->get_instance_id());
            }
        }
    }

    ~JSCallableCustom() override {
        auto ctx_impl = ctx_impl_weak_.lock();
        if (!ctx_impl) {
            return;
        }
        if (ctx_impl->check_owner_thread() && !ctx_impl->is_disposed()) {
            ctx_impl->handle_registry().detach_and_free(this, ctx_impl->raw_context());
        } else {
            ctx_impl->handle_registry().detach_and_defer(this, ctx_impl->runtime_impl()->deferred_queue());
        }
    }

    uint32_t hash() const override {
        uintptr_t p = reinterpret_cast<uintptr_t>(ptr_key_);
        return static_cast<uint32_t>(p ^ (p >> 32));
    }

    godot::String get_as_text() const override {
        return godot::String("JSFunction::Callable");
    }

    CompareEqualFunc get_compare_equal_func() const override {
        return &JSCallableCustom::compare_equal;
    }

    CompareLessFunc get_compare_less_func() const override {
        return &JSCallableCustom::compare_less;
    }

    bool is_valid() const override {
        auto ctx_impl = ctx_impl_weak_.lock();
        return ctx_impl && !ctx_impl->is_disposed() && is_handle_valid();
    }

    godot::ObjectID get_object() const override {
        return owner_ctx_id_;
    }

    void call(
        const godot::Variant **p_arguments,
        int p_argcount,
        godot::Variant &r_return_value,
        GDExtensionCallError &r_call_error) const override {
        auto ctx_impl = ctx_impl_weak_.lock();
        if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid()) {
            r_call_error.error = GDEXTENSION_CALL_ERROR_INSTANCE_IS_NULL;
            r_return_value = godot::JSError::create(
                godot::JSError::INVALID_STATE, "JSFunction Callable target is disposed or invalid", "InvalidStateError");
            return;
        }
        if (!ctx_impl->check_owner_thread()) {
            r_call_error.error = GDEXTENSION_CALL_ERROR_INVALID_METHOD;
            r_return_value = godot::JSError::create(
                godot::JSError::INVALID_STATE, "JSFunction Callable invoked from non-owner thread", "ThreadError");
            return;
        }
        if (ctx_impl->runtime_impl()->is_paused() && ctx_impl->runtime_impl()->budget().entry_depth == 0) {
            r_call_error.error = GDEXTENSION_CALL_OK;
            r_return_value = godot::JSError::create(godot::JSError::INVALID_STATE,
                                                  "The JS Runtime is paused", "InvalidStateError");
            return;
        }

        r_call_error.error = GDEXTENSION_CALL_OK;
        r_return_value = invoke_js(*ctx_impl, raw_value(), {p_arguments, p_argcount});
    }

private:
    static bool compare_equal(const godot::CallableCustom *p_a, const godot::CallableCustom *p_b) {
        if (p_a == p_b) {
            return true;
        }
        auto *a = static_cast<const JSCallableCustom *>(p_a);
        auto *b = static_cast<const JSCallableCustom *>(p_b);
        return a->ptr_key_ != nullptr && a->ptr_key_ == b->ptr_key_ &&
               a->ctx_impl_weak_.lock() == b->ctx_impl_weak_.lock();
    }

    static bool compare_less(const godot::CallableCustom *p_a, const godot::CallableCustom *p_b) {
        auto *a = static_cast<const JSCallableCustom *>(p_a);
        auto *b = static_cast<const JSCallableCustom *>(p_b);
        return a->ptr_key_ < b->ptr_key_;
    }

    std::weak_ptr<JSContextImpl> ctx_impl_weak_;
    void *ptr_key_ = nullptr;
    godot::ObjectID owner_ctx_id_;
};

} // namespace

JSValue wrap_godot_callable(JSContextImpl *ctx_impl, const godot::Callable &callable) {
    auto *ctx = ctx_impl->raw_context();
    void *memory = js_malloc(ctx, sizeof(CallableDataOpaque));
    if (!memory) return JS_EXCEPTION;
    auto *data = new (memory) CallableDataOpaque{callable, ctx_impl->runtime_impl().get()};
    // Use the built-in empty name. No separate QuickJS carrier object or class ID.
    JSValue fn = JS_NewCClosure(ctx, js_call_godot_callable, nullptr, callable_data_finalizer, 0, 0, data);
    if (JS_IsException(fn)) callable_data_finalizer(data);
    return fn;
}

godot::Callable make_js_callable(const std::shared_ptr<JSContextImpl> &ctx_impl, JSValueConst fn_val) {
    if (!ctx_impl || ctx_impl->is_disposed() || !JS_IsFunction(ctx_impl->raw_context(), fn_val)) {
        return godot::Callable();
    }
    auto *custom = memnew(JSCallableCustom(ctx_impl, fn_val));
    return godot::Callable(custom);
}

} // namespace gdjs
