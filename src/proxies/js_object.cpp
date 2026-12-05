#include "proxies/js_object.h"

#include <algorithm>
#include <godot_cpp/core/class_db.hpp>

#include "core/execution_scope.h"
#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/marshaller.h"
#include "proxies/js_function.h"

namespace godot {

namespace {

bool report_query_failure(gdjs::JSContextImpl &ctx, bool failed, bool timed_out) {
    if (!failed && !timed_out) {
        return false;
    }
    Ref<JSError> err = gdjs::extract_js_error(ctx.raw_context(), JSError::RUNTIME_ERROR, timed_out);
    if (err->get_code() == JSError::MEMORY_ERROR || err->get_code() == JSError::TIMEOUT_ERROR) {
        ctx.runtime_impl()->mark_tainted();
    }
    ctx.emit_error(err);
    return true;
}

} // namespace

JSObject::~JSObject() {
    release_handle();
}

void JSObject::release_handle() {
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

Ref<JSObject> JSObject::create(const std::shared_ptr<gdjs::JSContextImpl> &p_ctx_impl, JSValueConst p_val) {
    Ref<JSObject> obj;
    obj.instantiate();
    obj->ctx_impl_weak_ = p_ctx_impl;
    if (p_ctx_impl && !p_ctx_impl->is_disposed() && p_ctx_impl->check_owner_thread()) {
        p_ctx_impl->handle_registry().attach(obj.ptr(), p_ctx_impl->raw_context(), p_val);
    }
    return obj;
}

bool JSObject::is_valid() const {
    auto ctx_impl = ctx_impl_weak_.lock();
    return ctx_impl && !ctx_impl->is_disposed() && is_handle_valid();
}

Ref<JSContext> JSObject::get_context() const {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || !ctx_impl->owner_godot_obj()) {
        return Ref<JSContext>();
    }
    return Ref<JSContext>(ctx_impl->owner_godot_obj());
}

Variant JSObject::get_property(const StringName &p_name) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid()) {
        return JSError::create(JSError::INVALID_STATE, "JSObject is invalid or disposed", "InvalidStateError");
    }
    if (!ctx_impl->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSObject.get_property called from non-owner thread", "ThreadError");
    }
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    JSAtom atom = ctx_impl->get_atom(p_name);
    Variant out;
    Ref<JSError> err;
    {
        gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
        JSValue val = JS_GetProperty(raw_ctx, raw_value(), atom);
        if (JS_IsException(val)) {
            err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
        } else {
            const bool converted = gdjs::Marshaller::try_js_to_variant(ctx_impl.get(), val, out);
            JS_FreeValue(raw_ctx, val);
            if (!converted || scope.did_time_out()) {
                err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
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

bool JSObject::set_property(const StringName &p_name, const Variant &p_value) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return false;
    }
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    JSAtom atom = ctx_impl->get_atom(p_name);
    int res = -1;
    Ref<JSError> err;
    {
        gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
        JSValue js_val = gdjs::Marshaller::variant_to_js(ctx_impl.get(), p_value);
        if (JS_IsException(js_val)) {
            err = gdjs::extract_js_error(raw_ctx, JSError::SECURITY_ERROR, scope.did_time_out());
        } else {
            res = JS_SetProperty(raw_ctx, raw_value(), atom, js_val);
            if (res < 0) {
                err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
            }
        }
    }
    if (err.is_valid()) {
        ctx_impl->emit_error(err);
        return false;
    }
    return res == 1;
}

bool JSObject::has_property(const StringName &p_name) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return false;
    }
    JSAtom atom = ctx_impl->get_atom(p_name);
    gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
    int res = JS_HasProperty(ctx_impl->raw_context(), raw_value(), atom);
    return !report_query_failure(*ctx_impl, res < 0, scope.did_time_out()) && res == 1;
}

bool JSObject::delete_property(const StringName &p_name) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return false;
    }
    JSAtom atom = ctx_impl->get_atom(p_name);
    gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
    int res = JS_DeleteProperty(ctx_impl->raw_context(), raw_value(), atom, 0);
    return !report_query_failure(*ctx_impl, res < 0, scope.did_time_out()) && res == 1;
}

PackedStringArray JSObject::get_own_property_names() {
    PackedStringArray out;
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return out;
    }
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
    JSPropertyEnum *props = nullptr;
    uint32_t count = 0;
    int res = JS_GetOwnPropertyNames(raw_ctx, &props, &count, raw_value(), JS_GPN_STRING_MASK | JS_GPN_ENUM_ONLY);
    if (res == 0) {
        for (uint32_t i = 0; i < count; ++i) {
            const char *cstr = JS_AtomToCString(raw_ctx, props[i].atom);
            if (!cstr) {
                res = -1;
                break;
            }
            out.append(String::utf8(cstr));
            JS_FreeCString(raw_ctx, cstr);
        }
        JS_FreePropertyEnum(raw_ctx, props, count);
    }
    return report_query_failure(*ctx_impl, res < 0, scope.did_time_out()) ? PackedStringArray() : out;
}

Variant JSObject::call_method(const StringName &p_method_name, const Array &p_args) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid()) {
        return JSError::create(JSError::INVALID_STATE, "JSObject is invalid or disposed", "InvalidStateError");
    }
    if (!ctx_impl->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSObject.call_method called from non-owner thread", "ThreadError");
    }

    ::JSContext *raw_ctx = ctx_impl->raw_context();
    JSAtom atom = ctx_impl->get_atom(p_method_name);
    Variant out;
    Ref<JSError> err;

    {
        gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
        JSValue fn = JS_GetProperty(raw_ctx, raw_value(), atom);
        if (JS_IsException(fn)) {
            err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
        } else if (!JS_IsFunction(raw_ctx, fn)) {
            JS_FreeValue(raw_ctx, fn);
            err = JSError::create(JSError::RUNTIME_ERROR, "Property '" + String(p_method_name) + "' is not a function", "TypeError");
        } else {
            int argc = static_cast<int>(p_args.size());
            constexpr int kInline = 8;
            JSValue inline_argv[kInline];
            std::vector<JSValue> heap_argv;
            JSValue *argv = inline_argv;
            if (argc > kInline) {
                heap_argv.resize(static_cast<size_t>(argc), JS_UNDEFINED);
                argv = heap_argv.data();
            }

            bool arg_ok = true;
            for (int i = 0; i < argc; ++i) {
                argv[i] = gdjs::Marshaller::variant_to_js(ctx_impl.get(), p_args[i]);
                if (JS_IsException(argv[i])) {
                    for (int j = 0; j < i; ++j) JS_FreeValue(raw_ctx, argv[j]);
                    err = gdjs::extract_js_error(raw_ctx, JSError::SECURITY_ERROR, scope.did_time_out());
                    arg_ok = false;
                    break;
                }
            }

            if (arg_ok) {
                JSValue res = JS_Call(raw_ctx, fn, raw_value(), argc, argv);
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
            JS_FreeValue(raw_ctx, fn);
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

bool JSObject::is_array() const {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return false;
    }
    return JS_IsArray(raw_value());
}

bool JSObject::instanceof_class(const Ref<JSFunction> &p_constructor) const {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return false;
    }
    if (p_constructor.is_null() || p_constructor->context_impl_weak().lock() != ctx_impl ||
        !p_constructor->is_valid()) {
        return false;
    }
    gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
    int res = JS_IsInstanceOf(ctx_impl->raw_context(), raw_value(), p_constructor->raw_value());
    return !report_query_failure(*ctx_impl, res < 0, scope.did_time_out()) && res == 1;
}

Dictionary JSObject::to_dictionary(int64_t p_max_depth) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return Dictionary();
    }
    gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
    int depth = static_cast<int>(std::clamp<int64_t>(p_max_depth, 0, gdjs::Marshaller::kDefaultMaxDepth));
    Dictionary out = gdjs::Marshaller::js_object_to_dictionary(ctx_impl.get(), raw_value(), depth);
    return report_query_failure(*ctx_impl, JS_HasException(ctx_impl->raw_context()), scope.did_time_out()) ?
        Dictionary() : out;
}

Array JSObject::to_array(int64_t p_max_depth) {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !is_handle_valid() || !ctx_impl->check_owner_thread()) {
        return Array();
    }
    gdjs::JSExecutionScope scope(ctx_impl->runtime_impl(), true);
    if (!JS_IsArray(raw_value())) {
        return Array();
    }
    Variant out;
    int depth = static_cast<int>(std::clamp<int64_t>(p_max_depth, 0, gdjs::Marshaller::kDefaultMaxDepth));
    bool converted = gdjs::Marshaller::try_js_to_variant(ctx_impl.get(), raw_value(), out, depth);
    if (report_query_failure(*ctx_impl, !converted, scope.did_time_out())) {
        return Array();
    }
    return out;
}

bool JSObject::_get(const StringName &p_name, Variant &r_ret) const {
    auto *self = const_cast<JSObject *>(this);
    if (!self->has_property(p_name)) {
        return false;
    }
    r_ret = self->get_property(p_name);
    return true;
}

bool JSObject::_set(const StringName &p_name, const Variant &p_value) {
    return set_property(p_name, p_value);
}

void JSObject::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_valid"), &JSObject::is_valid);
    ClassDB::bind_method(D_METHOD("get_context"), &JSObject::get_context);
    ClassDB::bind_method(D_METHOD("get_property", "name"), &JSObject::get_property);
    ClassDB::bind_method(D_METHOD("set_property", "name", "value"), &JSObject::set_property);
    ClassDB::bind_method(D_METHOD("has_property", "name"), &JSObject::has_property);
    ClassDB::bind_method(D_METHOD("delete_property", "name"), &JSObject::delete_property);
    ClassDB::bind_method(D_METHOD("get_own_property_names"), &JSObject::get_own_property_names);
    ClassDB::bind_method(D_METHOD("call_method", "method_name", "args"), &JSObject::call_method, DEFVAL(Array()));
    ClassDB::bind_method(D_METHOD("is_array"), &JSObject::is_array);
    ClassDB::bind_method(D_METHOD("instanceof_class", "constructor"), &JSObject::instanceof_class);
    ClassDB::bind_method(D_METHOD("to_dictionary", "max_depth"), &JSObject::to_dictionary, DEFVAL(8));
    ClassDB::bind_method(D_METHOD("to_array", "max_depth"), &JSObject::to_array, DEFVAL(8));
}

} // namespace godot
