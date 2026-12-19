#include "invoke/js_invoker.h"

#include <utility>
#include <vector>

#include "core/execution_scope.h"
#include "core/js_context.h"
#include "interop/marshaller.h"

namespace gdjs {
namespace {
using godot::JSError;
using godot::Ref;
using godot::Variant;

class JsArguments {
    ::JSContext *ctx_;
    static constexpr int inline_count = 8;
    JSValue local_[inline_count];
    std::vector<JSValue> overflow_;
    JSValue *data_;
    int size_ = 0;

public:
    JsArguments(::JSContext *ctx, int count) : ctx_(ctx), data_(local_) {
        if (count > inline_count) {
            overflow_.resize(count);
            data_ = overflow_.data();
        }
    }
    JsArguments(const JsArguments &) = delete;
    JsArguments &operator=(const JsArguments &) = delete;
    ~JsArguments() {
        for (int i = 0; i < size_; ++i) JS_FreeValue(ctx_, data_[i]);
    }
    JSValue *data() { return data_; }
    bool append(JSValue value) {
        if (JS_IsException(value)) return false;
        data_[size_++] = value;
        return true;
    }
};

struct Result {
    Variant value;
    Ref<JSError> error;
};

void execute(JSContextImpl &context, JSExecutionScope &scope, JSValueConst fn,
             JSValueConst receiver, Arguments args, CallKind kind, Result &out) {
    auto *ctx = context.raw_context();
    JsArguments values(ctx, args.count);
    for (int i = 0; i < args.count; ++i) {
        // An earlier conversion may run user code that resizes the source array.
        if (args.array && i >= args.array->size()) {
            out.error = JSError::create(JSError::INVALID_STATE, "Argument array changed during conversion", "InvalidStateError");
            return;
        }
        const Variant &arg = args.array ? (*args.array)[i] : *args.pointers[i];
        if (!values.append(Marshaller::variant_to_js(&context, arg))) {
            out.error = extract_js_error(ctx, JSError::SECURITY_ERROR, scope.did_time_out());
            return;
        }
    }
    if (context.is_disposed()) {
        out.error = JSError::create(JSError::INVALID_STATE, "Context disposed during invocation", "InvalidStateError");
        return;
    }

    JSValue result = kind == CallKind::Constructor
        ? JS_CallConstructor(ctx, fn, args.count, values.data())
        : JS_Call(ctx, fn, receiver, args.count, values.data());
    // A fresh Result already holds nil. Void host batches have nothing to decode.
    const bool empty = JS_IsUndefined(result) || JS_IsNull(result);
    const bool ok = empty ? !JS_HasException(ctx)
                          : !JS_IsException(result) && Marshaller::try_js_to_variant(&context, result, out.value);
    JS_FreeValue(ctx, result);
    if (!ok || scope.did_time_out()) {
        out.error = extract_js_error(ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
    }
}

Variant finish(JSContextImpl &context, Result &result) {
    if (result.error.is_null()) return std::move(result.value);
    auto code = result.error->get_code();
    if (code == JSError::MEMORY_ERROR || code == JSError::TIMEOUT_ERROR) {
        context.runtime_impl()->mark_tainted();
    }
    context.emit_error(result.error);
    return result.error;
}
} // namespace

godot::Variant invoke_js(JSContextImpl &context, JSValueConst fn, Arguments args,
                         CallKind kind, const godot::Variant *receiver) {
    Result out;
    {
        JSExecutionScope scope(context.runtime_impl(), true);
        JSValue self = receiver ? Marshaller::variant_to_js(&context, *receiver) : JS_UNDEFINED;
        if (JS_IsException(self)) {
            out.error = extract_js_error(context.raw_context(), JSError::SECURITY_ERROR, scope.did_time_out());
        } else {
            execute(context, scope, fn, self, args, kind, out);
            JS_FreeValue(context.raw_context(), self);
        }
    }
    return finish(context, out);
}

godot::Variant invoke_method(JSContextImpl &context, JSValueConst object,
                             const godot::StringName &method, Arguments args) {
    Result out;
    {
        JSExecutionScope scope(context.runtime_impl(), true);
        auto *ctx = context.raw_context();
        JSValue fn = JS_GetProperty(ctx, object, context.bindings().get_atom(method));
        if (JS_IsException(fn)) {
            out.error = extract_js_error(ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
        } else if (!JS_IsFunction(ctx, fn)) {
            out.error = JSError::create(JSError::RUNTIME_ERROR, "Property '" + godot::String(method) + "' is not a function", "TypeError");
        } else {
            execute(context, scope, fn, object, args, CallKind::Function, out);
        }
        JS_FreeValue(ctx, fn);
    }
    return finish(context, out);
}
} // namespace gdjs
