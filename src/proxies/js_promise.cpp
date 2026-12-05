#include "proxies/js_promise.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/object.hpp>

#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/marshaller.h"
#include "proxies/js_object.h"

namespace godot {

namespace {

JSValue promise_reaction_cb(
    ::JSContext *ctx,
    JSValueConst /*this_val*/,
    int argc,
    JSValueConst *argv,
    int magic,
    JSValue *func_data) {
    auto *ctx_impl = static_cast<gdjs::JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_UNDEFINED;
    }

    uint64_t promise_obj_id = 0;
    if (JS_ToBigUint64(ctx, &promise_obj_id, func_data[0]) < 0) {
        return JS_EXCEPTION;
    }
    Ref<JSPromise> js_promise(Object::cast_to<JSPromise>(ObjectDB::get_instance(promise_obj_id)));
    if (js_promise.is_null()) {
        return JS_UNDEFINED;
    }

    bool is_rejected = (magic != 0);
    const bool is_module = !JS_IsUndefined(func_data[1]);
    Variant settled_val;
    if (is_rejected) {
        settled_val = gdjs::js_value_to_error(ctx, argc > 0 ? argv[0] : JS_UNDEFINED, JSError::RUNTIME_ERROR);
    } else if (is_module) {
        settled_val = JSObject::create(ctx_impl->shared_from_this(), func_data[1]);
    } else if (argc > 0 && !gdjs::Marshaller::try_js_to_variant(ctx_impl, argv[0], settled_val)) {
        settled_val = gdjs::extract_js_error(ctx, JSError::RUNTIME_ERROR, ctx_impl->runtime_impl()->budget().timed_out);
        is_rejected = true;
    }

    js_promise->on_settled(is_rejected, settled_val);
    if (is_module && is_rejected) {
        Ref<JSError> err = settled_val;
        ctx_impl->emit_error(err);
    }
    return JS_UNDEFINED;
}

} // namespace

JSPromise::~JSPromise() {
    release_handle();
}

void JSPromise::release_handle() {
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

Ref<JSPromise> JSPromise::create(const std::shared_ptr<gdjs::JSContextImpl> &p_ctx_impl, JSValueConst p_promise,
                                 JSValueConst module_namespace) {
    Ref<JSPromise> p;
    p.instantiate();
    p->ctx_impl_weak_ = p_ctx_impl;
    if (p_ctx_impl && !p_ctx_impl->is_disposed() && p_ctx_impl->check_owner_thread()) {
        ::JSContext *raw_ctx = p_ctx_impl->raw_context();
        p_ctx_impl->handle_registry().attach(p.ptr(), raw_ctx, p_promise);

        JSPromiseStateEnum st = JS_PromiseState(raw_ctx, p_promise);
        if (st == JS_PROMISE_FULFILLED) {
            JSValue res = JS_PromiseResult(raw_ctx, p_promise);
            p->state_ = FULFILLED;
            if (!JS_IsUndefined(module_namespace)) {
                p->result_ = JSObject::create(p_ctx_impl, module_namespace);
            } else if (!gdjs::Marshaller::try_js_to_variant(p_ctx_impl.get(), res, p->result_)) {
                p->state_ = REJECTED;
                p->result_ = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR,
                                                   p_ctx_impl->runtime_impl()->budget().timed_out);
            }
            JS_FreeValue(raw_ctx, res);
            // Defer signal emission so immediate `await promise.resolved` after creation won't miss it.
            p->call_deferred("_emit_deferred_settlement");
        } else if (st == JS_PROMISE_REJECTED) {
            JSValue res = JS_PromiseResult(raw_ctx, p_promise);
            p->state_ = REJECTED;
            p->result_ = gdjs::js_value_to_error(raw_ctx, res, JSError::RUNTIME_ERROR);
            JS_FreeValue(raw_ctx, res);
            p->call_deferred("_emit_deferred_settlement");
        } else {
            p->attach_reaction(p_ctx_impl, p_promise, module_namespace);
        }
    }
    return p;
}

void JSPromise::attach_reaction(const std::shared_ptr<gdjs::JSContextImpl> &ctx_impl, JSValueConst promise,
                                JSValueConst module_namespace) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    JSValue id_val = JS_NewBigUint64(raw_ctx, get_instance_id());
    JSValue on_resolve = JS_UNDEFINED;
    JSValue on_reject = JS_UNDEFINED;
    JSValue derived = JS_EXCEPTION;
    if (!JS_IsException(id_val)) {
        JSValueConst data[] = {id_val, module_namespace};
        on_resolve = JS_NewCFunctionData(raw_ctx, &promise_reaction_cb, 1, 0, 2, data);
        if (!JS_IsException(on_resolve)) {
            JSValueConst reject_data[] = {id_val, JS_IsUndefined(module_namespace) ? JS_UNDEFINED : JS_TRUE};
            on_reject = JS_NewCFunctionData(raw_ctx, &promise_reaction_cb, 1, 1, 2, reject_data);
            if (!JS_IsException(on_reject)) {
                derived = JS_PromiseThen(raw_ctx, promise, on_resolve, on_reject);
            }
        }
    }
    JS_FreeValue(raw_ctx, id_val);
    JS_FreeValue(raw_ctx, on_resolve);
    JS_FreeValue(raw_ctx, on_reject);
    if (JS_IsException(derived)) {
        state_ = REJECTED;
        result_ = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, ctx_impl->runtime_impl()->budget().timed_out);
        call_deferred("_emit_deferred_settlement");
    } else {
        JS_FreeValue(raw_ctx, derived);
    }
}

bool JSPromise::is_valid() const {
    auto ctx_impl = ctx_impl_weak_.lock();
    return ctx_impl && !ctx_impl->is_disposed() && is_handle_valid();
}

void JSPromise::on_settled(bool p_rejected, const Variant &p_value) {
    if (state_ != PENDING) {
        return;
    }
    state_ = p_rejected ? REJECTED : FULFILLED;
    result_ = p_value;
    emit_settled_signals(p_rejected, p_value);
}

void JSPromise::emit_settled_signals(bool p_rejected, const Variant &p_value) {
    if (signals_emitted_) {
        return;
    }
    signals_emitted_ = true;
    if (p_rejected) {
        emit_signal("rejected", p_value);
    } else {
        emit_signal("resolved", p_value);
    }
    emit_signal("settled", p_value, p_rejected);
}

void JSPromise::_emit_deferred_settlement() {
    emit_settled_signals(state_ == REJECTED, result_);
}

void JSPromise::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_valid"), &JSPromise::is_valid);
    ClassDB::bind_method(D_METHOD("get_state"), &JSPromise::get_state);
    ClassDB::bind_method(D_METHOD("get_result"), &JSPromise::get_result);
    ClassDB::bind_method(D_METHOD("_emit_deferred_settlement"), &JSPromise::_emit_deferred_settlement);

    ADD_SIGNAL(MethodInfo("resolved", PropertyInfo(Variant::NIL, "value")));
    ADD_SIGNAL(MethodInfo("rejected", PropertyInfo(Variant::OBJECT, "error", PROPERTY_HINT_RESOURCE_TYPE, "JSError")));
    ADD_SIGNAL(MethodInfo("settled", PropertyInfo(Variant::NIL, "result"), PropertyInfo(Variant::BOOL, "is_rejected")));

    BIND_ENUM_CONSTANT(PENDING);
    BIND_ENUM_CONSTANT(FULFILLED);
    BIND_ENUM_CONSTANT(REJECTED);
}

} // namespace godot
