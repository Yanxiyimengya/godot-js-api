#include "interop/marshaller.h"

#include <cmath>
#include <cstring>

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_float64_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_int64_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "builtins/builtin_types.h"
#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/callable_bridge.h"
#include "interop/native_value.h"
#include "interop/object_wrapper.h"
#include "proxies/js_function.h"
#include "proxies/js_object.h"
#include "proxies/js_promise.h"

namespace gdjs {

namespace {

constexpr int64_t kMaxSafeInt = 9007199254740991LL;  // 2^53 - 1
constexpr int64_t kMinSafeInt = -9007199254740991LL; // -(2^53 - 1)

bool is_plain_object(::JSContext *ctx, JSValueConst val) {
    if (!JS_IsObject(val) || JS_IsArray(val) || JS_IsFunction(ctx, val)) {
        return false;
    }
    JSValue proto = JS_GetPrototype(ctx, val);
    if (JS_IsException(proto) || JS_IsNull(proto)) {
        return JS_IsNull(proto);
    }
    JSValue global = JS_GetGlobalObject(ctx);
    JSValue ctor = JS_GetPropertyStr(ctx, global, "Object");
    JSValue object_proto = JS_IsException(ctor) ? JS_EXCEPTION : JS_GetPropertyStr(ctx, ctor, "prototype");
    bool plain = JS_IsObject(object_proto) && JS_IsStrictEqual(ctx, proto, object_proto);
    JS_FreeValue(ctx, object_proto);
    JS_FreeValue(ctx, ctor);
    JS_FreeValue(ctx, global);
    JS_FreeValue(ctx, proto);
    return plain;
}

bool reserve_entries(::JSContext *ctx, size_t &remaining, size_t count) {
    if (count > remaining) {
        JS_ThrowRangeError(ctx, "Godot container conversion exceeds the entry limit");
        return false;
    }
    remaining -= count;
    return true;
}

template <class PackedArray>
godot::Variant copy_packed_array(::JSContext *ctx, const uint8_t *data, size_t byte_length, size_t element_size) {
    PackedArray out;
    if (out.resize(static_cast<int64_t>(byte_length / element_size)) != godot::OK) {
        JS_ThrowOutOfMemory(ctx);
        return {};
    }
    if (byte_length > 0) {
        std::memcpy(out.ptrw(), data, byte_length);
    }
    return out;
}

JSValue throw_security_error(::JSContext *ctx, const char *msg) {
    JSValue err = JS_NewError(ctx);
    JS_DefinePropertyValueStr(ctx, err, "name", JS_NewString(ctx, "SecurityError"), JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE);
    JS_DefinePropertyValueStr(ctx, err, "message", JS_NewString(ctx, msg), JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE);
    return JS_Throw(ctx, err);
}

} // namespace

JSValue Marshaller::variant_to_js(JSContextImpl *ctx_impl, const godot::Variant &val, int max_depth) {
    return variant_to_js_impl(ctx_impl, val, 0, max_depth, nullptr);
}

JSValue Marshaller::variant_to_js_impl(
    JSContextImpl *ctx_impl,
    const godot::Variant &val,
    int depth,
    int max_depth,
    std::unordered_set<const void *> *visited) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    if (depth > max_depth) {
        return JS_ThrowRangeError(raw_ctx, "Maximum conversion depth (%d) exceeded", max_depth);
    }

    switch (val.get_type()) {
        case godot::Variant::NIL:
            return JS_NULL;
        case godot::Variant::BOOL:
            return JS_NewBool(raw_ctx, static_cast<bool>(val));
        case godot::Variant::INT: {
            int64_t i = static_cast<int64_t>(val);
            if (ctx_impl->int64_as_bigint()) {
                return JS_NewBigInt64(raw_ctx, i);
            }
#ifdef DEBUG_ENABLED
            if (i > kMaxSafeInt || i < kMinSafeInt) {
                WARN_PRINT("GodotJS: int64 value exceeds JS MAX_SAFE_INTEGER (2^53-1) and will lose precision; enable int64_as_bigint if exact precision is required.");
            }
#endif
            return JS_NewFloat64(raw_ctx, static_cast<double>(i));
        }
        case godot::Variant::FLOAT:
            return JS_NewFloat64(raw_ctx, static_cast<double>(val));
        case godot::Variant::STRING:
        case godot::Variant::STRING_NAME:
        case godot::Variant::NODE_PATH: {
            godot::CharString utf8 = godot::String(val).utf8();
            return JS_NewStringLen(raw_ctx, utf8.get_data(), static_cast<size_t>(utf8.length()));
        }
        case godot::Variant::VECTOR2:
            return builtins::wrap_vector2(ctx_impl, static_cast<godot::Vector2>(val));
        case godot::Variant::VECTOR2I:
            return builtins::wrap_vector2i(ctx_impl, static_cast<godot::Vector2i>(val));
        case godot::Variant::VECTOR3:
            return builtins::wrap_vector3(ctx_impl, static_cast<godot::Vector3>(val));
        case godot::Variant::VECTOR3I:
            return builtins::wrap_vector3i(ctx_impl, static_cast<godot::Vector3i>(val));
        case godot::Variant::VECTOR4:
            return builtins::wrap_vector4(ctx_impl, static_cast<godot::Vector4>(val));
        case godot::Variant::VECTOR4I:
            return builtins::wrap_vector4i(ctx_impl, static_cast<godot::Vector4i>(val));
        case godot::Variant::COLOR:
            return builtins::wrap_color(ctx_impl, static_cast<godot::Color>(val));
        case godot::Variant::RECT2:
            return builtins::wrap_rect2(ctx_impl, static_cast<godot::Rect2>(val));
        case godot::Variant::RECT2I:
            return builtins::wrap_rect2i(ctx_impl, static_cast<godot::Rect2i>(val));
        case godot::Variant::QUATERNION:
            return builtins::wrap_quaternion(ctx_impl, static_cast<godot::Quaternion>(val));
        case godot::Variant::BASIS:
            return builtins::wrap_basis(ctx_impl, static_cast<godot::Basis>(val));
        case godot::Variant::TRANSFORM2D:
            return builtins::wrap_transform2d(ctx_impl, static_cast<godot::Transform2D>(val));
        case godot::Variant::TRANSFORM3D:
            return builtins::wrap_transform3d(ctx_impl, static_cast<godot::Transform3D>(val));
        case godot::Variant::PLANE:
            return builtins::wrap_plane(ctx_impl, static_cast<godot::Plane>(val));
        case godot::Variant::AABB:
            return builtins::wrap_aabb(ctx_impl, static_cast<godot::AABB>(val));

        case godot::Variant::PACKED_BYTE_ARRAY: {
            if (!ctx_impl->has_capability(godot::JSRuntime::CAP_TYPED_ARRAYS)) {
                return wrap_native_value(ctx_impl, val);
            }
            godot::PackedByteArray pba = val;
            return JS_NewUint8ArrayCopy(raw_ctx, pba.ptr(), static_cast<size_t>(pba.size()));
        }
        case godot::Variant::PACKED_INT32_ARRAY: {
            if (!ctx_impl->has_capability(godot::JSRuntime::CAP_TYPED_ARRAYS)) {
                return wrap_native_value(ctx_impl, val);
            }
            godot::PackedInt32Array pia = val;
            size_t byte_len = static_cast<size_t>(pia.size()) * sizeof(int32_t);
            JSValue ab = JS_NewArrayBufferCopy(raw_ctx, reinterpret_cast<const uint8_t *>(pia.ptr()), byte_len);
            if (JS_IsException(ab)) return ab;
            JSValue ta = JS_NewTypedArray(raw_ctx, 1, &ab, JS_TYPED_ARRAY_INT32);
            JS_FreeValue(raw_ctx, ab);
            return ta;
        }
        case godot::Variant::PACKED_INT64_ARRAY: {
            if (!ctx_impl->has_capability(godot::JSRuntime::CAP_TYPED_ARRAYS)) {
                return wrap_native_value(ctx_impl, val);
            }
            godot::PackedInt64Array array = val;
            const size_t byte_length = static_cast<size_t>(array.size()) * sizeof(int64_t);
            JSValue buffer = JS_NewArrayBufferCopy(raw_ctx, reinterpret_cast<const uint8_t *>(array.ptr()), byte_length);
            if (JS_IsException(buffer)) {
                return buffer;
            }
            JSValue typed = JS_NewTypedArray(raw_ctx, 1, &buffer, JS_TYPED_ARRAY_BIG_INT64);
            JS_FreeValue(raw_ctx, buffer);
            return typed;
        }
        case godot::Variant::PACKED_FLOAT32_ARRAY: {
            if (!ctx_impl->has_capability(godot::JSRuntime::CAP_TYPED_ARRAYS)) {
                return wrap_native_value(ctx_impl, val);
            }
            godot::PackedFloat32Array pfa = val;
            size_t byte_len = static_cast<size_t>(pfa.size()) * sizeof(float);
            JSValue ab = JS_NewArrayBufferCopy(raw_ctx, reinterpret_cast<const uint8_t *>(pfa.ptr()), byte_len);
            if (JS_IsException(ab)) return ab;
            JSValue ta = JS_NewTypedArray(raw_ctx, 1, &ab, JS_TYPED_ARRAY_FLOAT32);
            JS_FreeValue(raw_ctx, ab);
            return ta;
        }
        case godot::Variant::PACKED_FLOAT64_ARRAY: {
            if (!ctx_impl->has_capability(godot::JSRuntime::CAP_TYPED_ARRAYS)) {
                return wrap_native_value(ctx_impl, val);
            }
            godot::PackedFloat64Array pda = val;
            size_t byte_len = static_cast<size_t>(pda.size()) * sizeof(double);
            JSValue ab = JS_NewArrayBufferCopy(raw_ctx, reinterpret_cast<const uint8_t *>(pda.ptr()), byte_len);
            if (JS_IsException(ab)) return ab;
            JSValue ta = JS_NewTypedArray(raw_ctx, 1, &ab, JS_TYPED_ARRAY_FLOAT64);
            JS_FreeValue(raw_ctx, ab);
            return ta;
        }

        case godot::Variant::ARRAY: {
            godot::Array arr = val;
            JSValue js_arr = JS_NewArray(raw_ctx);
            if (JS_IsException(js_arr)) return js_arr;
            for (int64_t i = 0; i < arr.size(); ++i) {
                JSValue elem = variant_to_js_impl(ctx_impl, arr[i], depth + 1, max_depth, visited);
                if (JS_IsException(elem)) {
                    JS_FreeValue(raw_ctx, js_arr);
                    return JS_EXCEPTION;
                }
                JS_SetPropertyUint32(raw_ctx, js_arr, static_cast<uint32_t>(i), elem);
            }
            return js_arr;
        }

        case godot::Variant::DICTIONARY: {
            godot::Dictionary dict = val;
            godot::Array keys = dict.keys();
            bool all_string_keys = true;
            for (int64_t i = 0; i < keys.size(); ++i) {
                auto t = keys[i].get_type();
                if (t != godot::Variant::STRING && t != godot::Variant::STRING_NAME) {
                    all_string_keys = false;
                    break;
                }
            }

            if (all_string_keys) {
                JSValue obj = JS_NewObject(raw_ctx);
                if (JS_IsException(obj)) return obj;
                for (int64_t i = 0; i < keys.size(); ++i) {
                    godot::StringName k(keys[i]);
                    JSAtom atom = ctx_impl->get_atom(k);
                    JSValue v = variant_to_js_impl(ctx_impl, dict[keys[i]], depth + 1, max_depth, visited);
                    if (JS_IsException(v)) {
                        JS_FreeValue(raw_ctx, obj);
                        return JS_EXCEPTION;
                    }
                    JS_SetProperty(raw_ctx, obj, atom, v);
                }
                return obj;
            } else {
                // Non-string keys -> JS Map
                JSValue global = JS_GetGlobalObject(raw_ctx);
                JSValue map_ctor = JS_GetPropertyStr(raw_ctx, global, "Map");
                JSValue js_map = JS_CallConstructor(raw_ctx, map_ctor, 0, nullptr);
                JS_FreeValue(raw_ctx, map_ctor);
                JS_FreeValue(raw_ctx, global);
                if (JS_IsException(js_map)) return js_map;

                JSValue set_fn = JS_GetPropertyStr(raw_ctx, js_map, "set");
                for (int64_t i = 0; i < keys.size(); ++i) {
                    JSValue kv[2];
                    kv[0] = variant_to_js_impl(ctx_impl, keys[i], depth + 1, max_depth, visited);
                    if (JS_IsException(kv[0])) {
                        JS_FreeValue(raw_ctx, set_fn);
                        JS_FreeValue(raw_ctx, js_map);
                        return JS_EXCEPTION;
                    }
                    kv[1] = variant_to_js_impl(ctx_impl, dict[keys[i]], depth + 1, max_depth, visited);
                    if (JS_IsException(kv[1])) {
                        JS_FreeValue(raw_ctx, kv[0]);
                        JS_FreeValue(raw_ctx, set_fn);
                        JS_FreeValue(raw_ctx, js_map);
                        return JS_EXCEPTION;
                    }
                    JSValue res = JS_Call(raw_ctx, set_fn, js_map, 2, kv);
                    JS_FreeValue(raw_ctx, kv[0]);
                    JS_FreeValue(raw_ctx, kv[1]);
                    JS_FreeValue(raw_ctx, res);
                }
                JS_FreeValue(raw_ctx, set_fn);
                return js_map;
            }
        }

        case godot::Variant::CALLABLE:
            return wrap_godot_callable(ctx_impl, static_cast<godot::Callable>(val));

        case godot::Variant::OBJECT: {
            godot::Object *obj = val;
            if (!obj) {
                return JS_NULL;
            }
            // Check same-context JS proxy handles; reject cross-context handles with SECURITY_ERROR!
            if (auto *js_obj = godot::Object::cast_to<godot::JSObject>(obj)) {
                auto owner = js_obj->context_impl_weak().lock();
                if (!owner || owner.get() != ctx_impl || !js_obj->is_handle_valid()) {
                    return throw_security_error(raw_ctx, "Cross-context or invalid JSObject handle rejected");
                }
                return JS_DupValue(raw_ctx, js_obj->raw_value());
            }
            if (auto *js_fn = godot::Object::cast_to<godot::JSFunction>(obj)) {
                auto owner = js_fn->context_impl_weak().lock();
                if (!owner || owner.get() != ctx_impl || !js_fn->is_handle_valid()) {
                    return throw_security_error(raw_ctx, "Cross-context or invalid JSFunction handle rejected");
                }
                return JS_DupValue(raw_ctx, js_fn->raw_value());
            }
            if (auto *js_prom = godot::Object::cast_to<godot::JSPromise>(obj)) {
                auto owner = js_prom->context_impl_weak().lock();
                if (!owner || owner.get() != ctx_impl || !js_prom->is_handle_valid()) {
                    return throw_security_error(raw_ctx, "Cross-context or invalid JSPromise handle rejected");
                }
                return JS_DupValue(raw_ctx, js_prom->raw_value());
            }

            // Regular Godot Object -> wrap safely.
            return wrap_godot_object(ctx_impl, obj);
        }

        case godot::Variant::RID:
        case godot::Variant::SIGNAL:
        case godot::Variant::PROJECTION:
        case godot::Variant::PACKED_STRING_ARRAY:
        case godot::Variant::PACKED_VECTOR2_ARRAY:
        case godot::Variant::PACKED_VECTOR3_ARRAY:
        case godot::Variant::PACKED_COLOR_ARRAY:
        case godot::Variant::PACKED_VECTOR4_ARRAY:
            return wrap_native_value(ctx_impl, val);
        default:
            return JS_ThrowTypeError(raw_ctx, "Unsupported Godot Variant type");
    }
}

bool Marshaller::try_js_to_variant(JSContextImpl *ctx_impl, JSValueConst val, godot::Variant &out, int max_depth) {
    ConversionState state;
    out = js_to_variant_impl(ctx_impl, val, 0, max_depth, state);
    return !JS_HasException(ctx_impl->raw_context());
}

godot::Variant Marshaller::js_to_variant_impl(
    JSContextImpl *ctx_impl,
    JSValueConst val,
    int depth,
    int max_depth,
    ConversionState &state) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    if (JS_IsException(val) || depth > max_depth) {
        return {};
    }

    if (JS_IsNull(val) || JS_IsUndefined(val)) {
        return godot::Variant();
    }
    if (JS_IsBool(val)) {
        return JS_ToBool(raw_ctx, val) != 0;
    }
    if (JS_IsBigInt(val)) {
        int64_t out = 0;
        if (JS_ToBigInt64(raw_ctx, &out, val) == 0) {
            JSValue roundtrip = JS_NewBigInt64(raw_ctx, out);
            if (JS_IsException(roundtrip)) {
                return {};
            }
            bool exact = JS_IsStrictEqual(raw_ctx, val, roundtrip);
            JS_FreeValue(raw_ctx, roundtrip);
            if (exact) {
                return out;
            }
        }
        if (!JS_HasException(raw_ctx)) {
            JS_ThrowRangeError(raw_ctx, "BigInt exceeds 64-bit signed integer range");
        }
        return {};
    }
    if (JS_IsNumber(val)) {
        double d = 0.0;
        JS_ToFloat64(raw_ctx, &d, val);
        if (std::isfinite(d) && std::floor(d) == d && d >= static_cast<double>(kMinSafeInt) && d <= static_cast<double>(kMaxSafeInt)) {
            return static_cast<int64_t>(d);
        }
        return d;
    }
    if (JS_IsString(val)) {
        size_t len = 0;
        const char *cstr = JS_ToCStringLen(raw_ctx, &len, val);
        godot::String s;
        if (cstr) {
            s = godot::String::utf8(cstr, static_cast<int64_t>(len));
            JS_FreeCString(raw_ctx, cstr);
        }
        return s;
    }

    if (!JS_IsObject(val)) {
        return godot::Variant();
    }

    // 1. Builtin math types (Vector2, Vector3, Color)
    godot::Variant builtin_out;
    if (builtins::try_unwrap_builtin(ctx_impl, val, builtin_out) ||
        try_unwrap_native_value(ctx_impl, val, builtin_out)) {
        return builtin_out;
    }

    // 2. Wrapped Godot Object
    godot::Object *gd_obj = nullptr;
    if (try_unwrap_godot_object(ctx_impl, val, &gd_obj)) {
        return gd_obj ? godot::Variant(gd_obj) : godot::Variant();
    }

    // 3. JS Function -> JSFunction proxy
    if (JS_IsFunction(raw_ctx, val)) {
        return godot::JSFunction::create(ctx_impl->shared_from_this(), val);
    }

    // 4. JS Promise -> JSPromise proxy
    if (JS_PromiseState(raw_ctx, val) != JS_PROMISE_NOT_A_PROMISE) {
        return godot::JSPromise::create(ctx_impl->shared_from_this(), val);
    }

    const int array_type = JS_GetTypedArrayType(val);
    if (array_type >= 0) {
        size_t offset = 0;
        size_t length = 0;
        JSValue buffer = JS_GetTypedArrayBuffer(raw_ctx, val, &offset, &length, nullptr);
        if (JS_IsException(buffer)) {
            return {};
        }

        size_t size = 0;
        const uint8_t *data = JS_GetArrayBuffer(raw_ctx, &size, buffer);
        godot::Variant out;
        if (offset > size || length > size - offset || (!data && JS_HasException(raw_ctx))) {
            if (!JS_HasException(raw_ctx)) {
                JS_ThrowTypeError(raw_ctx, "TypedArray buffer is out of bounds");
            }
        } else {
            const uint8_t *src = length > 0 ? data + offset : nullptr;
            switch (array_type) {
                case JS_TYPED_ARRAY_INT32:
                    out = copy_packed_array<godot::PackedInt32Array>(raw_ctx, src, length, sizeof(int32_t));
                    break;
                case JS_TYPED_ARRAY_BIG_INT64:
                    out = copy_packed_array<godot::PackedInt64Array>(raw_ctx, src, length, sizeof(int64_t));
                    break;
                case JS_TYPED_ARRAY_FLOAT32:
                    out = copy_packed_array<godot::PackedFloat32Array>(raw_ctx, src, length, sizeof(float));
                    break;
                case JS_TYPED_ARRAY_FLOAT64:
                    out = copy_packed_array<godot::PackedFloat64Array>(raw_ctx, src, length, sizeof(double));
                    break;
                default:
                    out = copy_packed_array<godot::PackedByteArray>(raw_ctx, src, length, 1);
                    break;
            }
        }
        JS_FreeValue(raw_ctx, buffer);
        return out;
    }

    if (JS_IsArrayBuffer(val)) {
        size_t size = 0;
        const uint8_t *data = JS_GetArrayBuffer(raw_ctx, &size, val);
        if (JS_HasException(raw_ctx)) {
            return {};
        }
        return copy_packed_array<godot::PackedByteArray>(raw_ctx, data, size, 1);
    }

    if (JS_IsArray(val)) {
        godot::Array out;
        void *ptr = JS_VALUE_GET_PTR(val);
        if (!state.visited.insert(ptr).second) {
            return out;
        }
        JSValue length = JS_GetPropertyStr(raw_ctx, val, "length");
        uint32_t count = 0;
        const bool valid_length = !JS_IsException(length) && JS_ToUint32(raw_ctx, &count, length) == 0;
        JS_FreeValue(raw_ctx, length);
        if (valid_length && reserve_entries(raw_ctx, state.remaining_entries, count)) {
            if (out.resize(count) != godot::OK) {
                JS_ThrowOutOfMemory(raw_ctx);
            } else {
                for (uint32_t i = 0; i < count; ++i) {
                    JSValue element = JS_GetPropertyUint32(raw_ctx, val, i);
                    godot::Variant converted = js_to_variant_impl(ctx_impl, element, depth + 1, max_depth, state);
                    JS_FreeValue(raw_ctx, element);
                    if (JS_HasException(raw_ctx)) {
                        break;
                    }
                    out[i] = converted;
                }
            }
        }
        state.visited.erase(ptr);
        return out;
    }

    if (JS_IsMap(val)) {
        godot::Dictionary out;
        void *ptr = JS_VALUE_GET_PTR(val);
        if (!state.visited.insert(ptr).second) {
            return out;
        }
        JSValue entries = JS_GetPropertyStr(raw_ctx, val, "entries");
        JSValue iter = JS_IsException(entries) ? JS_EXCEPTION : JS_Call(raw_ctx, entries, val, 0, nullptr);
        JS_FreeValue(raw_ctx, entries);
        if (!JS_IsException(iter)) {
            JSValue next = JS_GetPropertyStr(raw_ctx, iter, "next");
            while (!JS_HasException(raw_ctx)) {
                JSValue step = JS_Call(raw_ctx, next, iter, 0, nullptr);
                if (JS_IsException(step)) {
                    break;
                }
                JSValue done = JS_GetPropertyStr(raw_ctx, step, "done");
                bool has_value = !JS_IsException(done) && !JS_ToBool(raw_ctx, done);
                JS_FreeValue(raw_ctx, done);
                if (!has_value || !reserve_entries(raw_ctx, state.remaining_entries, 1)) {
                    JS_FreeValue(raw_ctx, step);
                    break;
                }
                JSValue pair = JS_GetPropertyStr(raw_ctx, step, "value");
                JS_FreeValue(raw_ctx, step);
                if (JS_IsException(pair)) {
                    break;
                }
                JSValue key = JS_GetPropertyUint32(raw_ctx, pair, 0);
                godot::Variant gd_key = js_to_variant_impl(ctx_impl, key, depth + 1, max_depth, state);
                JS_FreeValue(raw_ctx, key);
                if (!JS_HasException(raw_ctx)) {
                    JSValue value = JS_GetPropertyUint32(raw_ctx, pair, 1);
                    godot::Variant gd_value = js_to_variant_impl(ctx_impl, value, depth + 1, max_depth, state);
                    JS_FreeValue(raw_ctx, value);
                    if (!JS_HasException(raw_ctx)) {
                        out[gd_key] = gd_value;
                    }
                }
                JS_FreeValue(raw_ctx, pair);
            }
            JS_FreeValue(raw_ctx, next);
            JS_FreeValue(raw_ctx, iter);
        }
        state.visited.erase(ptr);
        return out;
    }

    if (is_plain_object(raw_ctx, val)) {
        return convert_object(ctx_impl, val, depth, max_depth, state);
    }
    if (JS_HasException(raw_ctx)) {
        return {};
    }
    return godot::JSObject::create(ctx_impl->shared_from_this(), val);
}

godot::Dictionary Marshaller::convert_object(
    JSContextImpl *ctx_impl, JSValueConst obj, int depth, int max_depth, ConversionState &state) {
    godot::Dictionary out;
    void *ptr = JS_VALUE_GET_PTR(obj);
    if (!state.visited.insert(ptr).second) {
        return out;
    }
    ::JSContext *ctx = ctx_impl->raw_context();
    JSPropertyEnum *props = nullptr;
    uint32_t count = 0;
    if (JS_GetOwnPropertyNames(ctx, &props, &count, obj, JS_GPN_STRING_MASK | JS_GPN_ENUM_ONLY) == 0) {
        if (reserve_entries(ctx, state.remaining_entries, count)) {
            for (uint32_t i = 0; i < count; ++i) {
                const char *key = JS_AtomToCString(ctx, props[i].atom);
                if (!key) {
                    break;
                }
                JSValue value = JS_GetProperty(ctx, obj, props[i].atom);
                godot::Variant converted = js_to_variant_impl(ctx_impl, value, depth + 1, max_depth, state);
                JS_FreeValue(ctx, value);
                godot::String name = godot::String::utf8(key);
                JS_FreeCString(ctx, key);
                if (JS_HasException(ctx)) {
                    break;
                }
                out[name] = converted;
            }
        }
        JS_FreePropertyEnum(ctx, props, count);
    }
    state.visited.erase(ptr);
    return out;
}

godot::Dictionary Marshaller::js_object_to_dictionary(JSContextImpl *ctx_impl, JSValueConst obj, int max_depth) {
    if (!JS_IsObject(obj)) {
        return {};
    }
    ConversionState state;
    return convert_object(ctx_impl, obj, 0, max_depth, state);
}

} // namespace gdjs
