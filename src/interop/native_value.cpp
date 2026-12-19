#include "interop/native_value.h"
#include "interop/signal_connections.h"

#include <array>
#include <new>

#include "core/js_context.h"
#include "interop/callable_bridge.h"
#include "interop/marshaller.h"

namespace gdjs {
namespace {

godot::Variant snapshot(const godot::Variant &value) {
    switch (value.get_type()) {
        case godot::Variant::PACKED_BYTE_ARRAY:
            return static_cast<godot::PackedByteArray>(value).duplicate();
        case godot::Variant::PACKED_INT32_ARRAY:
            return static_cast<godot::PackedInt32Array>(value).duplicate();
        case godot::Variant::PACKED_INT64_ARRAY:
            return static_cast<godot::PackedInt64Array>(value).duplicate();
        case godot::Variant::PACKED_FLOAT32_ARRAY:
            return static_cast<godot::PackedFloat32Array>(value).duplicate();
        case godot::Variant::PACKED_FLOAT64_ARRAY:
            return static_cast<godot::PackedFloat64Array>(value).duplicate();
        case godot::Variant::PACKED_STRING_ARRAY:
            return static_cast<godot::PackedStringArray>(value).duplicate();
        case godot::Variant::PACKED_VECTOR2_ARRAY:
            return static_cast<godot::PackedVector2Array>(value).duplicate();
        case godot::Variant::PACKED_VECTOR3_ARRAY:
            return static_cast<godot::PackedVector3Array>(value).duplicate();
        case godot::Variant::PACKED_COLOR_ARRAY:
            return static_cast<godot::PackedColorArray>(value).duplicate();
        case godot::Variant::PACKED_VECTOR4_ARRAY:
            return static_cast<godot::PackedVector4Array>(value).duplicate();
        default:
            return value;
    }
}

void finalize_native_value(::JSRuntime *runtime, JSValue value) {
    auto *rt = static_cast<JSRuntimeImpl *>(JS_GetRuntimeOpaque(runtime));
    if (auto *stored = static_cast<godot::Variant *>(JS_GetOpaque(value, rt->class_ids().native_value))) {
        stored->~Variant();
        js_free_rt(runtime, stored);
    }
}

JSValue type_name(::JSContext *raw, JSValueConst receiver, int /*argc*/, JSValueConst * /*args*/) {
    auto *ctx = static_cast<JSContextImpl *>(JS_GetContextOpaque(raw));
    if (!ctx || ctx->is_disposed()) {
        return JS_ThrowTypeError(raw, "JSContext is disposed");
    }
    auto *value = static_cast<godot::Variant *>(JS_GetOpaque2(raw, receiver, ctx->runtime_impl()->class_ids().native_value));
    if (!value) {
        return JS_EXCEPTION;
    }
    godot::CharString name = godot::Variant::get_type_name(value->get_type()).utf8();
    return JS_NewStringLen(raw, name.get_data(), name.length());
}

enum Operation { CALL, GET, SET, GET_AT, SET_AT };

JSValue operate(::JSContext *raw, JSValueConst receiver, int argc, JSValueConst *args, int operation) {
    auto *ctx = static_cast<JSContextImpl *>(JS_GetContextOpaque(raw));
    if (!ctx || ctx->is_disposed()) {
        return JS_ThrowTypeError(raw, "JSContext is disposed");
    }
    auto *value = static_cast<godot::Variant *>(JS_GetOpaque2(raw, receiver, ctx->runtime_impl()->class_ids().native_value));
    if (!value) {
        return JS_EXCEPTION;
    }

    const bool indexed = operation == GET_AT || operation == SET_AT;
    const bool writing = operation == SET || operation == SET_AT;
    if (argc < (writing ? 2 : 1) || (indexed ? !JS_IsNumber(args[0]) : !JS_IsString(args[0]))) {
        return JS_ThrowTypeError(raw, "Expected a member name or numeric index and, for writes, a value");
    }
    godot::StringName member;
    uint64_t index = 0;
    if (indexed) {
        if (JS_ToIndex(raw, &index, args[0]) < 0) {
            return JS_EXCEPTION;
        }
    } else {
        size_t length = 0;
        const char *text = JS_ToCStringLen(raw, &length, args[0]);
        if (!text) {
            return JS_EXCEPTION;
        }
        const godot::String name = godot::String::utf8(text, length);
        JS_FreeCString(raw, text);
        member = godot::StringName(name);
    }

    if (operation == CALL) {
        constexpr int max_args = 32;
        const int arg_count = argc - 1;
        if (arg_count > max_args) {
            return JS_ThrowRangeError(raw, "Too many Godot value arguments");
        }
        const bool managed_signal = value->get_type() == godot::Variant::SIGNAL &&
            (member == godot::StringName("connect") || member == godot::StringName("disconnect") ||
             member == godot::StringName("is_connected"));
        std::array<godot::Variant, max_args> values;
        std::array<const godot::Variant *, max_args> pointers;
        for (int i = 0; i < arg_count; ++i) {
            if (i == 0 && managed_signal && JS_IsFunction(raw, args[1])) {
                values[i] = make_js_callable(ctx->shared_from_this(), args[1]);
            } else if (!Marshaller::try_js_to_variant(ctx, args[i + 1], values[i])) {
                return JS_EXCEPTION;
            }
            pointers[i] = &values[i];
        }
        if (ctx->is_disposed()) {
            return JS_ThrowTypeError(raw, "JSContext is disposed");
        }
        godot::Variant result;
        GDExtensionCallError error{};
        value->callp(member, pointers.data(), arg_count, result, error);
        if (error.error != GDEXTENSION_CALL_OK) {
            return JS_ThrowTypeError(raw, "Godot value method call failed (%d)", static_cast<int>(error.error));
        }
        if (managed_signal && arg_count > 0 && values[0].get_type() == godot::Variant::CALLABLE) {
            const godot::Signal signal = *value;
            const godot::Callable callback = values[0];
            if (member == godot::StringName("connect") && static_cast<int64_t>(result) == godot::OK) {
                ctx->connections().track(signal, callback);
            } else if (member == godot::StringName("disconnect")) {
                ctx->connections().untrack(signal, callback);
            }
        }
        return Marshaller::variant_to_js(ctx, result);
    }

    bool valid = false;
    bool out_of_bounds = false;
    godot::Variant result;
    if (writing) {
        godot::Variant input;
        if (!Marshaller::try_js_to_variant(ctx, args[1], input)) {
            return JS_EXCEPTION;
        }
        if (ctx->is_disposed()) {
            return JS_ThrowTypeError(raw, "JSContext is disposed");
        }
        if (indexed) {
            value->set_indexed(static_cast<int64_t>(index), input, valid, out_of_bounds);
        } else {
            value->set_named(member, input, valid);
        }
    } else if (indexed) {
        result = value->get_indexed(static_cast<int64_t>(index), valid, out_of_bounds);
    } else {
        result = value->get_named(member, valid);
    }
    if (out_of_bounds) {
        return JS_ThrowRangeError(raw, "Godot value index is out of bounds");
    }
    if (!valid) {
        return JS_ThrowTypeError(raw, "Invalid Godot value member or value type");
    }
    return writing ? JS_UNDEFINED : Marshaller::variant_to_js(ctx, result);
}

const JSCFunctionListEntry value_methods[] = {
    JS_CFUNC_DEF("get_type_name", 0, type_name),
    JS_CFUNC_MAGIC_DEF("call", 1, operate, CALL),
    JS_CFUNC_MAGIC_DEF("get", 1, operate, GET),
    JS_CFUNC_MAGIC_DEF("set", 2, operate, SET),
    JS_CFUNC_MAGIC_DEF("get_at", 1, operate, GET_AT),
    JS_CFUNC_MAGIC_DEF("set_at", 2, operate, SET_AT),
};

} // namespace

void register_native_value_class(::JSRuntime *runtime, JSClassID class_id) {
    JSClassDef definition{};
    definition.class_name = "GodotValue";
    definition.finalizer = finalize_native_value;
    JS_NewClass(runtime, class_id, &definition);
}

JSValue wrap_native_value(JSContextImpl *context, const godot::Variant &value) {
    auto *raw = context->raw_context();
    const JSClassID class_id = context->runtime_impl()->class_ids().native_value;
    JSValue prototype = JS_GetClassProto(raw, class_id);
    const bool needs_prototype = JS_IsNull(prototype) || JS_IsUndefined(prototype);
    JS_FreeValue(raw, prototype);
    if (needs_prototype) {
        prototype = JS_NewObjectProto(raw, JS_NULL);
        if (JS_IsException(prototype)) {
            return prototype;
        }
        if (JS_SetPropertyFunctionList(raw, prototype, value_methods, std::size(value_methods)) < 0) {
            JS_FreeValue(raw, prototype);
            return JS_EXCEPTION;
        }
        JS_SetClassProto(raw, class_id, prototype);
    }
    JSValue object = JS_NewObjectClass(raw, class_id);
    if (JS_IsException(object)) {
        return object;
    }
    void *memory = js_malloc(raw, sizeof(godot::Variant));
    if (!memory) {
        JS_FreeValue(raw, object);
        return JS_EXCEPTION;
    }
    JS_SetOpaque(object, new (memory) godot::Variant(snapshot(value)));
    return object;
}

bool try_unwrap_native_value(JSContextImpl *context, JSValueConst value, godot::Variant &out) {
    if (auto *stored = static_cast<godot::Variant *>(JS_GetOpaque(value, context->runtime_impl()->class_ids().native_value))) {
        out = snapshot(*stored);
        return true;
    }
    return false;
}

} // namespace gdjs
