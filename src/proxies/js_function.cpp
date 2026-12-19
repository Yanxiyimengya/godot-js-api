#include "proxies/js_function.h"


#include <godot_cpp/core/class_db.hpp>

#include "invoke/js_invoker.h"
#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/callable_bridge.h"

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

Variant JSFunction::call_internal(gdjs::Arguments args, gdjs::CallKind kind, const Variant *receiver) {
    auto context = ctx_impl_weak_.lock();
    if (!context || context->is_disposed() || !is_handle_valid()) {
        return JSError::create(JSError::INVALID_STATE, "JSFunction is invalid or disposed", "InvalidStateError");
    }
    if (!context->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSFunction invoked from non-owner thread", "ThreadError");
    }
    return gdjs::invoke_js(*context, raw_value(), args, kind, receiver);
}

Variant JSFunction::invoke(const Variant **p_args, GDExtensionInt p_arg_count, GDExtensionCallError &r_error) {
    r_error.error = GDEXTENSION_CALL_OK;
    return call_internal({p_args, static_cast<int>(p_arg_count)}, gdjs::CallKind::Function);
}

Variant JSFunction::invokev(const Array &p_args) {
    return call_internal(gdjs::Arguments(p_args), gdjs::CallKind::Function);
}

Variant JSFunction::call_with_this(const Variant &p_this_arg, const Array &p_args) {
    return call_internal(gdjs::Arguments(p_args), gdjs::CallKind::Function, &p_this_arg);
}

Variant JSFunction::construct(const Array &p_args) {
    return call_internal(gdjs::Arguments(p_args), gdjs::CallKind::Constructor);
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
