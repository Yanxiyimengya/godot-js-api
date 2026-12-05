#include "proxies/js_function.h"

#include <vector>

#include <godot_cpp/core/class_db.hpp>

#include "core/execution_scope.h"
#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/callable_bridge.h"
#include "interop/marshaller.h"

namespace godot {

JSFunction::~JSFunction() {
    release_handle();
}

void JSFunction::release_handle() {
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

Ref<JSFunction> JSFunction::create(const std::shared_ptr<gdjs::JSContextImpl> &p_ctx_impl, JSValueConst p_val) {
    Ref<JSFunction> fn;
    fn.instantiate();
    fn->ctx_impl_weak_ = p_ctx_impl;
    if (p_ctx_impl && !p_ctx_impl->is_disposed() && p_ctx_impl->check_owner_thread()) {
        p_ctx_impl->handle_registry().attach(fn.ptr(), p_ctx_impl->raw_context(), p_val);
    }
    return fn;
}

bool JSFunction::is_valid() const {
    auto ctx_impl = ctx_impl_weak_.lock();
    return ctx_impl && !ctx_impl->is_disposed() && is_handle_valid();
}

Ref<JSContext> JSFunction::get_context() const {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || !ctx_impl->owner_godot_obj()) {
        return Ref<JSContext>();
    }
    return Ref<JSContext>(ctx_impl->owner_godot_obj());
}

Variant JSFunction::call_internal(JSValueConst this_val, const Variant *const *args, int argc) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid()) {
        return JSError::create(JSError::INVALID_STATE, "JSFunction is invalid or disposed", "InvalidStateError");
    }
    if (!ctx_impl->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSFunction invoked from non-owner thread", "ThreadError");
    }

    ::JSContext *raw_ctx = ctx_impl->raw_context();
    constexpr int kInline = 8;
    JSValue inline_argv[kInline];
    std::vector<JSValue> heap_argv;
    JSValue *argv = inline_argv;
    if (argc > kInline) {
        heap_argv.resize(static_cast<size_t>(argc), JS_UNDEFINED);
        argv = heap_argv.data();
    }

    Variant out;
    Ref<JSError> err;
    {
        gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
        bool arg_ok = true;
        for (int i = 0; i < argc; ++i) {
            argv[i] = gdjs::Marshaller::variant_to_js(ctx_impl.get(), *args[i]);
            if (JS_IsException(argv[i])) {
                for (int j = 0; j < i; ++j) JS_FreeValue(raw_ctx, argv[j]);
                err = gdjs::extract_js_error(raw_ctx, JSError::SECURITY_ERROR, scope.did_time_out());
                arg_ok = false;
                break;
            }
        }

        if (arg_ok) {
            JSValue res = JS_Call(raw_ctx, raw_value(), this_val, argc, argv);
            for (int i = 0; i < argc; ++i) JS_FreeValue(raw_ctx, argv[i]);
            if (JS_IsException(res)) {
                err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
            } else {
                const bool converted = gdjs::Marshaller::try_js_to_variant(ctx_impl.get(), res, out);
                JS_FreeValue(raw_ctx, res);
                if (!converted || scope.did_time_out()) {
                    err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
                }
            }
        }
    }

    if (err.is_valid()) {
        if (err->get_code() == JSError::MEMORY_ERROR || err->get_code() == JSError::TIMEOUT_ERROR) {
            ctx_impl->runtime_impl()->mark_tainted();
        }
        ctx_impl->emit_error(err);
        return err;
    }

    return out;
}

Variant JSFunction::invoke(const Variant **p_args, GDExtensionInt p_arg_count, GDExtensionCallError &r_error) {
    r_error.error = GDEXTENSION_CALL_OK;
    return call_internal(JS_UNDEFINED, p_args, static_cast<int>(p_arg_count));
}

Variant JSFunction::invokev(const Array &p_args) {
    int argc = static_cast<int>(p_args.size());
    std::vector<Variant> owned(static_cast<size_t>(argc));
    std::vector<const Variant *> ptrs(static_cast<size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        owned[static_cast<size_t>(i)] = p_args[i];
        ptrs[static_cast<size_t>(i)] = &owned[static_cast<size_t>(i)];
    }
    return call_internal(JS_UNDEFINED, ptrs.data(), argc);
}

Variant JSFunction::call_with_this(const Variant &p_this_arg, const Array &p_args) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSFunction is invalid or accessed from wrong thread", "InvalidStateError");
    }
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
    JSValue js_this = gdjs::Marshaller::variant_to_js(ctx_impl.get(), p_this_arg);
    if (JS_IsException(js_this)) {
        Ref<JSError> err = gdjs::extract_js_error(raw_ctx, JSError::SECURITY_ERROR, scope.did_time_out());
        ctx_impl->emit_error(err);
        return err;
    }

    int argc = static_cast<int>(p_args.size());
    std::vector<Variant> owned(static_cast<size_t>(argc));
    std::vector<const Variant *> ptrs(static_cast<size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        owned[static_cast<size_t>(i)] = p_args[i];
        ptrs[static_cast<size_t>(i)] = &owned[static_cast<size_t>(i)];
    }
    Variant ret = call_internal(js_this, ptrs.data(), argc);
    JS_FreeValue(raw_ctx, js_this);
    return ret;
}

Variant JSFunction::construct(const Array &p_args) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid()) {
        return JSError::create(JSError::INVALID_STATE, "JSFunction is invalid or disposed", "InvalidStateError");
    }
    if (!ctx_impl->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSFunction.construct called from non-owner thread", "ThreadError");
    }

    ::JSContext *raw_ctx = ctx_impl->raw_context();
    int argc = static_cast<int>(p_args.size());
    std::vector<JSValue> argv(static_cast<size_t>(argc), JS_UNDEFINED);
    Variant out;
    Ref<JSError> err;
    {
        gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
        bool arg_ok = true;
        for (int i = 0; i < argc; ++i) {
            argv[static_cast<size_t>(i)] = gdjs::Marshaller::variant_to_js(ctx_impl.get(), p_args[i]);
            if (JS_IsException(argv[static_cast<size_t>(i)])) {
                for (int j = 0; j < i; ++j) JS_FreeValue(raw_ctx, argv[static_cast<size_t>(j)]);
                err = gdjs::extract_js_error(raw_ctx, JSError::SECURITY_ERROR, scope.did_time_out());
                arg_ok = false;
                break;
            }
        }
        if (arg_ok) {
            JSValue res = JS_CallConstructor(raw_ctx, raw_value(), argc, argv.data());
            for (JSValue v : argv) JS_FreeValue(raw_ctx, v);
            if (JS_IsException(res)) {
                err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
            } else {
                const bool converted = gdjs::Marshaller::try_js_to_variant(ctx_impl.get(), res, out);
                JS_FreeValue(raw_ctx, res);
                if (!converted || scope.did_time_out()) {
                    err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
                }
            }
        }
    }

    if (err.is_valid()) {
        if (err->get_code() == JSError::MEMORY_ERROR || err->get_code() == JSError::TIMEOUT_ERROR) {
            ctx_impl->runtime_impl()->mark_tainted();
        }
        ctx_impl->emit_error(err);
        return err;
    }

    return out;
}

Callable JSFunction::to_callable() {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return Callable();
    }
    return gdjs::make_js_callable(ctx_impl, raw_value());
}

void JSFunction::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_valid"), &JSFunction::is_valid);
    ClassDB::bind_method(D_METHOD("get_context"), &JSFunction::get_context);
    ClassDB::bind_vararg_method(METHOD_FLAGS_DEFAULT, "invoke", &JSFunction::invoke, MethodInfo("invoke"));
    ClassDB::bind_method(D_METHOD("invokev", "args"), &JSFunction::invokev);
    ClassDB::bind_method(D_METHOD("call_with_this", "this_arg", "args"), &JSFunction::call_with_this, DEFVAL(Array()));
    ClassDB::bind_method(D_METHOD("construct", "args"), &JSFunction::construct, DEFVAL(Array()));
    ClassDB::bind_method(D_METHOD("to_callable"), &JSFunction::to_callable);
}

} // namespace godot
