#include "values/packed_arrays.h"

#include <cstring>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_float64_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_int64_array.hpp>

namespace gdjs::packed {
namespace {

template <class Array>
JSValue copy_to_js(::JSContext *ctx, const Array &array, JSTypedArrayEnum type) {
    const auto bytes = static_cast<size_t>(array.size()) * sizeof(*array.ptr());
    JSValue buffer = JS_NewArrayBufferCopy(ctx, reinterpret_cast<const uint8_t *>(array.ptr()), bytes);
    if (JS_IsException(buffer)) return buffer;
    JSValue result = JS_NewTypedArray(ctx, 1, &buffer, type);
    JS_FreeValue(ctx, buffer);
    return result;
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

} // namespace

JSValue encode(::JSContext *ctx, const godot::Variant &value) {
    using namespace godot;
    switch (value.get_type()) {
        case Variant::PACKED_BYTE_ARRAY: {
            PackedByteArray bytes = value;
            return JS_NewUint8ArrayCopy(ctx, bytes.ptr(), static_cast<size_t>(bytes.size()));
        }
        case Variant::PACKED_INT32_ARRAY:
            return copy_to_js<PackedInt32Array>(ctx, value, JS_TYPED_ARRAY_INT32);
        case Variant::PACKED_INT64_ARRAY:
            return copy_to_js<PackedInt64Array>(ctx, value, JS_TYPED_ARRAY_BIG_INT64);
        case Variant::PACKED_FLOAT32_ARRAY:
            return copy_to_js<PackedFloat32Array>(ctx, value, JS_TYPED_ARRAY_FLOAT32);
        case Variant::PACKED_FLOAT64_ARRAY:
            return copy_to_js<PackedFloat64Array>(ctx, value, JS_TYPED_ARRAY_FLOAT64);
        default:
            return JS_ThrowTypeError(ctx, "Unsupported packed array");
    }
}

godot::Variant decode(::JSContext *raw_ctx, JSValueConst val, int array_type) {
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

    return {};
}
} // namespace gdjs::packed
