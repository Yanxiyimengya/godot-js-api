#include "interop/callable_bridge.h"

#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/array.hpp>

#include "core/execution_scope.h"
#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/marshaller.h"

namespace gdjs {

namespace {

struct CallableDataOpaque {
    godot::Callable callable;
    JSRuntimeImpl *rt_impl = nullptr;
};

void callable_data_finalizer(::JSRuntime * /*rt*/, JSValue val) {
    auto *opaque = static_cast<CallableDataOpaque *>(JS_GetOpaque(val, 0));
    // Note: JS_GetOpaque requires class_id; we retrieve runtime opaque to fetch callable_data class_id.
    (void)opaque;
}

void callable_data_finalizer_rt(::JSRuntime *rt, JSValue val) {
    auto *rt_impl = static_cast<JSRuntimeImpl *>(JS_GetRuntimeOpaque(rt));
    if (!rt_impl) {
        return;
    }
    auto *opaque = static_cast<CallableDataOpaque *>(JS_GetOpaque(val, rt_impl->class_ids().callable_data));
    if (!opaque) {
        return;
    }
    // Queue Godot Callable (as Variant) to deferred release queue to prevent GC finalizer reentrancy!
    rt_impl->deferred_queue().enqueue_variant(godot::Variant(opaque->callable));
    opaque->~CallableDataOpaque();
    js_free_rt(rt, opaque);
}

JSValue js_call_godot_callable(
    ::JSContext *ctx,
    JSValueConst /*this_val*/,
    int argc,
    JSValueConst *argv,
    int /*magic*/,
    JSValue *func_data) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    auto *rt_impl = ctx_impl->runtime_impl().get();
    auto *opaque = static_cast<CallableDataOpaque *>(JS_GetOpaque(func_data[0], rt_impl->class_ids().callable_data));
    if (!opaque || !opaque->callable.is_valid()) {
        return JS_ThrowReferenceError(ctx, "Underlying Godot Callable is invalid");
    }

    godot::Array gd_args;
    if (gd_args.resize(argc) != godot::OK) {
        return JS_ThrowOutOfMemory(ctx);
    }
    for (int i = 0; i < argc; ++i) {
        godot::Variant arg;
        if (!Marshaller::try_js_to_variant(ctx_impl, argv[i], arg)) {
            return JS_EXCEPTION;
        }
        gd_args[i] = arg;
    }
    if (ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }

    godot::Variant ret = opaque->callable.callv(gd_args);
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

        ::JSContext *raw_ctx = ctx_impl->raw_context();
        constexpr int kInlineArgs = 8;
        JSValue inline_argv[kInlineArgs];
        std::vector<JSValue> heap_argv;
        JSValue *argv = inline_argv;
        if (p_argcount > kInlineArgs) {
            heap_argv.resize(static_cast<size_t>(p_argcount), JS_UNDEFINED);
            argv = heap_argv.data();
        }

        godot::Ref<godot::JSError> err;
        godot::Variant out;
        {
            JSExecutionScope scope(ctx_impl->runtime_impl(), true);
            for (int i = 0; i < p_argcount; ++i) {
                argv[i] = Marshaller::variant_to_js(ctx_impl.get(), *p_arguments[i]);
                if (JS_IsException(argv[i])) {
                    for (int j = 0; j < i; ++j) {
                        JS_FreeValue(raw_ctx, argv[j]);
                    }
                    auto err = extract_js_error(raw_ctx, godot::JSError::SECURITY_ERROR, scope.did_time_out());
                    ctx_impl->emit_error(err);
                    r_call_error.error = GDEXTENSION_CALL_OK;
                    r_return_value = err;
                    return;
                }
            }
            JSValue res = JS_Call(raw_ctx, raw_value(), JS_UNDEFINED, p_argcount, argv);
            for (int i = 0; i < p_argcount; ++i) {
                JS_FreeValue(raw_ctx, argv[i]);
            }
            bool converted = !JS_IsException(res) && Marshaller::try_js_to_variant(ctx_impl.get(), res, out);
            JS_FreeValue(raw_ctx, res);
            if (!converted || scope.did_time_out()) {
                err = extract_js_error(raw_ctx, godot::JSError::RUNTIME_ERROR, scope.did_time_out());
            }
        }

        r_call_error.error = GDEXTENSION_CALL_OK;
        if (err.is_valid()) {
            if (err->get_code() == godot::JSError::MEMORY_ERROR || err->get_code() == godot::JSError::TIMEOUT_ERROR) {
                ctx_impl->runtime_impl()->mark_tainted();
            }
            ctx_impl->emit_error(err);
            r_return_value = err;
            return;
        }

        r_return_value = out;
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

void register_callable_class_on_runtime(::JSRuntime *raw_rt, const RuntimeClassIDs &ids) {
    JSClassDef def{};
    def.class_name = "GodotCallableData";
    def.finalizer = &callable_data_finalizer_rt;
    JS_NewClass(raw_rt, ids.callable_data, &def);
}

JSValue wrap_godot_callable(JSContextImpl *ctx_impl, const godot::Callable &callable) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    auto *rt_impl = ctx_impl->runtime_impl().get();

    JSValue data_obj = JS_NewObjectClass(raw_ctx, rt_impl->class_ids().callable_data);
    if (JS_IsException(data_obj)) {
        return data_obj;
    }

    void *mem = js_malloc(raw_ctx, sizeof(CallableDataOpaque));
    if (!mem) {
        JS_FreeValue(raw_ctx, data_obj);
        return JS_ThrowOutOfMemory(raw_ctx);
    }
    auto *opaque = new (mem) CallableDataOpaque{callable, rt_impl};
    JS_SetOpaque(data_obj, opaque);

    JSValue fn = JS_NewCFunctionData(raw_ctx, &js_call_godot_callable, 0, 0, 1, &data_obj);
    JS_FreeValue(raw_ctx, data_obj);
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
