#pragma once

#include <cstddef>
#include <quickjs.h>

namespace gdjs {

// Each read returns one owned value. The caller has already checked the entry limit.
template <class Read>
JSValue make_js_array(::JSContext *ctx, int count, Read read) {
    if (count == 0) return JS_NewArray(ctx);

    // Bound temporary space per level. Stream unusually large containers.
    constexpr size_t scratch_limit = 64 * 1024;
    if (static_cast<size_t>(count) > scratch_limit / sizeof(JSValue)) {
        JSValue array = JS_NewArray(ctx);
        if (JS_IsException(array)) return array;
        for (int i = 0; i < count; ++i) {
            JSValue element = read(i);
            if (JS_IsException(element) ||
                JS_DefinePropertyValueUint32(ctx, array, i, element, JS_PROP_C_W_E | JS_PROP_THROW) < 0) {
                JS_FreeValue(ctx, array);
                return JS_EXCEPTION;
            }
        }
        return array;
    }

    JSValue local[8];
    auto *values = count <= 8 ? local : static_cast<JSValue *>(js_malloc(ctx, sizeof(JSValue) * count));
    if (!values) return JS_EXCEPTION;
    int converted = 0;
    for (; converted < count; ++converted) {
        values[converted] = read(converted);
        if (JS_IsException(values[converted])) break;
    }
    JSValue result = JS_EXCEPTION;
    if (converted == count) {
        // QuickJS consumes all elements even when construction fails.
        result = JS_NewArrayFrom(ctx, count, values);
    } else {
        for (int j = 0; j < converted; ++j) JS_FreeValue(ctx, values[j]);
    }
    if (values != local) js_free(ctx, values);
    return result;
}

} // namespace gdjs
