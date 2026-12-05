#include "builtins/builtin_types.h"

#include <cmath>
#include <iterator>
#include <new>

namespace gdjs::builtins {

namespace {

template <typename T>
struct ExtOpaque {
    T value;
};

void ext_finalizer(::JSRuntime *rt, JSValue val) {
    JSClassID cid = JS_GetClassID(val);
    if (cid == JS_INVALID_CLASS_ID) {
        return;
    }
    void *ptr = JS_GetOpaque(val, cid);
    if (ptr) {
        js_free_rt(rt, ptr);
    }
}

const RuntimeClassIDs *get_ids(::JSContext *ctx) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || !ctx_impl->runtime_impl()) {
        return nullptr;
    }
    return &ctx_impl->runtime_impl()->class_ids();
}

JSContextImpl *get_ctx_impl(::JSContext *ctx) {
    return static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
}

template <typename T>
JSValue wrap_raw(::JSContext *ctx, JSClassID cid, const T &v) {
    JSValue obj = JS_NewObjectClass(ctx, cid);
    if (JS_IsException(obj)) return obj;
    void *mem = js_malloc(ctx, sizeof(ExtOpaque<T>));
    if (!mem) {
        JS_FreeValue(ctx, obj);
        return JS_ThrowOutOfMemory(ctx);
    }
    new (mem) ExtOpaque<T>{v};
    JS_SetOpaque(obj, mem);
    return obj;
}

template <typename T>
JSValue construct_raw(::JSContext *ctx, JSValueConst new_target, JSClassID cid, const T &v) {
    JSValue proto = JS_IsUndefined(new_target) ? JS_GetClassProto(ctx, cid) : JS_GetPropertyStr(ctx, new_target, "prototype");
    if (JS_IsException(proto)) return proto;
    JSValue obj = JS_NewObjectProtoClass(ctx, proto, cid);
    JS_FreeValue(ctx, proto);
    if (JS_IsException(obj)) return obj;
    void *mem = js_malloc(ctx, sizeof(ExtOpaque<T>));
    if (!mem) {
        JS_FreeValue(ctx, obj);
        return JS_ThrowOutOfMemory(ctx);
    }
    new (mem) ExtOpaque<T>{v};
    JS_SetOpaque(obj, mem);
    return obj;
}

template <typename T>
ExtOpaque<T> *get_opaque_checked(::JSContext *ctx, JSValueConst val, JSClassID cid, const char *name) {
    auto *op = static_cast<ExtOpaque<T> *>(JS_GetOpaque2(ctx, val, cid));
    if (!op) {
        JS_ThrowTypeError(ctx, "Expected %s instance", name);
    }
    return op;
}

bool to_float(::JSContext *ctx, JSValueConst val, float &out) {
    double d = 0.0;
    if (JS_ToFloat64(ctx, &d, val) < 0) return false;
    out = static_cast<float>(d);
    return true;
}

bool to_i32(::JSContext *ctx, JSValueConst val, int32_t &out) {
    int32_t v = 0;
    if (JS_ToInt32(ctx, &v, val) < 0) return false;
    out = v;
    return true;
}

JSValue str_to_js(::JSContext *ctx, const godot::String &s) {
    godot::CharString utf8 = s.utf8();
    return JS_NewStringLen(ctx, utf8.get_data(), static_cast<size_t>(utf8.length()));
}

void ensure_ext_proto(JSContextImpl *ctx_impl, JSClassID cid, const char *name) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    JSValue proto = JS_GetClassProto(raw_ctx, cid);
    bool missing = JS_IsNull(proto) || JS_IsUndefined(proto);
    JS_FreeValue(raw_ctx, proto);
    if (missing) {
        install_builtin_type(ctx_impl, godot::String(name));
    }
}

bool install_ext_class(
    ::JSContext *raw_ctx,
    JSClassID cid,
    const char *name,
    JSCFunction *ctor_fn,
    int ctor_len,
    const JSCFunctionListEntry *funcs,
    int funcs_len) {
    JSValue proto = JS_NewObject(raw_ctx);
    if (JS_IsException(proto)) return false;
    if (JS_SetPropertyFunctionList(raw_ctx, proto, funcs, funcs_len) < 0) {
        JS_FreeValue(raw_ctx, proto);
        return false;
    }
    JSValue ctor = JS_NewCFunction2(raw_ctx, ctor_fn, name, ctor_len, JS_CFUNC_constructor, 0);
    if (JS_IsException(ctor)) {
        JS_FreeValue(raw_ctx, proto);
        return false;
    }
    JS_SetConstructor(raw_ctx, ctor, proto);
    JS_SetClassProto(raw_ctx, cid, proto);
    JSValue global = JS_GetGlobalObject(raw_ctx);
    int res = JS_SetPropertyStr(raw_ctx, global, name, ctor);
    JS_FreeValue(raw_ctx, global);
    return res >= 0;
}

// ============================================================================
// Vector2i
// ============================================================================
JSValue vec2i_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Vector2i v;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Vector2i> *>(JS_GetOpaque(argv[0], ids->builtin_vector2i))) {
            v = o->value;
        } else {
            int32_t s = 0;
            if (!to_i32(ctx, argv[0], s)) return JS_EXCEPTION;
            v = godot::Vector2i(s, s);
        }
    } else if (argc >= 2) {
        if (!to_i32(ctx, argv[0], v.x) || !to_i32(ctx, argv[1], v.y)) return JS_EXCEPTION;
    }
    return construct_raw(ctx, new_target, ids->builtin_vector2i, v);
}
JSValue vec2i_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Vector2i>(ctx, tv, ids->builtin_vector2i, "Vector2i") : nullptr;
    if (!o) return JS_EXCEPTION;
    return JS_NewInt32(ctx, m == 0 ? o->value.x : o->value.y);
}
JSValue vec2i_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Vector2i>(ctx, tv, ids->builtin_vector2i, "Vector2i") : nullptr;
    if (!o) return JS_EXCEPTION;
    int32_t v = 0;
    if (!to_i32(ctx, val, v)) return JS_EXCEPTION;
    if (m == 0) o->value.x = v; else o->value.y = v;
    return JS_UNDEFINED;
}
JSValue vec2i_add(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector2i>(ctx, tv, ids->builtin_vector2i, "Vector2i") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Vector2i>(ctx, argv[0], ids->builtin_vector2i, "Vector2i");
    if (!b) return JS_EXCEPTION;
    return wrap_raw(ctx, ids->builtin_vector2i, a->value + b->value);
}
JSValue vec2i_sub(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector2i>(ctx, tv, ids->builtin_vector2i, "Vector2i") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Vector2i>(ctx, argv[0], ids->builtin_vector2i, "Vector2i");
    if (!b) return JS_EXCEPTION;
    return wrap_raw(ctx, ids->builtin_vector2i, a->value - b->value);
}
JSValue vec2i_mul(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector2i>(ctx, tv, ids->builtin_vector2i, "Vector2i") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    if (auto *b = static_cast<ExtOpaque<godot::Vector2i> *>(JS_GetOpaque(argv[0], ids->builtin_vector2i)))
        return wrap_raw(ctx, ids->builtin_vector2i, a->value * b->value);
    int32_t s = 0;
    if (!to_i32(ctx, argv[0], s)) return JS_EXCEPTION;
    return wrap_raw(ctx, ids->builtin_vector2i, a->value * s);
}
JSValue vec2i_equals(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector2i>(ctx, tv, ids->builtin_vector2i, "Vector2i") : nullptr;
    if (!a) return JS_EXCEPTION;
    auto *b = (argc >= 1) ? static_cast<ExtOpaque<godot::Vector2i> *>(JS_GetOpaque(argv[0], ids->builtin_vector2i)) : nullptr;
    return JS_NewBool(ctx, b && a->value == b->value);
}
JSValue vec2i_clone(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector2i>(ctx, tv, ids->builtin_vector2i, "Vector2i") : nullptr;
    return a ? wrap_raw(ctx, ids->builtin_vector2i, a->value) : JS_EXCEPTION;
}
JSValue vec2i_length(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector2i>(ctx, tv, ids->builtin_vector2i, "Vector2i") : nullptr;
    return a ? JS_NewFloat64(ctx, a->value.length()) : JS_EXCEPTION;
}
JSValue vec2i_to_string(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector2i>(ctx, tv, ids->builtin_vector2i, "Vector2i") : nullptr;
    if (!a) return JS_EXCEPTION;
    return str_to_js(ctx, godot::String("Vector2i(") + godot::String::num_int64(a->value.x) + ", " + godot::String::num_int64(a->value.y) + ")");
}
const JSCFunctionListEntry kVec2iFuncs[] = {
    JS_CGETSET_MAGIC_DEF("x", vec2i_get, vec2i_set, 0),
    JS_CGETSET_MAGIC_DEF("y", vec2i_get, vec2i_set, 1),
    JS_CFUNC_DEF("add", 1, vec2i_add),
    JS_CFUNC_DEF("sub", 1, vec2i_sub),
    JS_CFUNC_DEF("mul", 1, vec2i_mul),
    JS_CFUNC_DEF("equals", 1, vec2i_equals),
    JS_CFUNC_DEF("clone", 0, vec2i_clone),
    JS_CFUNC_DEF("length", 0, vec2i_length),
    JS_CFUNC_DEF("toString", 0, vec2i_to_string),
};

// ============================================================================
// Vector3i
// ============================================================================
JSValue vec3i_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Vector3i v;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Vector3i> *>(JS_GetOpaque(argv[0], ids->builtin_vector3i))) {
            v = o->value;
        } else {
            int32_t s = 0;
            if (!to_i32(ctx, argv[0], s)) return JS_EXCEPTION;
            v = godot::Vector3i(s, s, s);
        }
    } else if (argc >= 3) {
        if (!to_i32(ctx, argv[0], v.x) || !to_i32(ctx, argv[1], v.y) || !to_i32(ctx, argv[2], v.z)) return JS_EXCEPTION;
    }
    return construct_raw(ctx, new_target, ids->builtin_vector3i, v);
}
JSValue vec3i_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Vector3i>(ctx, tv, ids->builtin_vector3i, "Vector3i") : nullptr;
    if (!o) return JS_EXCEPTION;
    return JS_NewInt32(ctx, m == 0 ? o->value.x : (m == 1 ? o->value.y : o->value.z));
}
JSValue vec3i_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Vector3i>(ctx, tv, ids->builtin_vector3i, "Vector3i") : nullptr;
    if (!o) return JS_EXCEPTION;
    int32_t v = 0;
    if (!to_i32(ctx, val, v)) return JS_EXCEPTION;
    if (m == 0) o->value.x = v; else if (m == 1) o->value.y = v; else o->value.z = v;
    return JS_UNDEFINED;
}
JSValue vec3i_add(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector3i>(ctx, tv, ids->builtin_vector3i, "Vector3i") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Vector3i>(ctx, argv[0], ids->builtin_vector3i, "Vector3i");
    if (!b) return JS_EXCEPTION;
    return wrap_raw(ctx, ids->builtin_vector3i, a->value + b->value);
}
JSValue vec3i_sub(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector3i>(ctx, tv, ids->builtin_vector3i, "Vector3i") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Vector3i>(ctx, argv[0], ids->builtin_vector3i, "Vector3i");
    if (!b) return JS_EXCEPTION;
    return wrap_raw(ctx, ids->builtin_vector3i, a->value - b->value);
}
JSValue vec3i_equals(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector3i>(ctx, tv, ids->builtin_vector3i, "Vector3i") : nullptr;
    if (!a) return JS_EXCEPTION;
    auto *b = (argc >= 1) ? static_cast<ExtOpaque<godot::Vector3i> *>(JS_GetOpaque(argv[0], ids->builtin_vector3i)) : nullptr;
    return JS_NewBool(ctx, b && a->value == b->value);
}
JSValue vec3i_clone(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector3i>(ctx, tv, ids->builtin_vector3i, "Vector3i") : nullptr;
    return a ? wrap_raw(ctx, ids->builtin_vector3i, a->value) : JS_EXCEPTION;
}
JSValue vec3i_to_string(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector3i>(ctx, tv, ids->builtin_vector3i, "Vector3i") : nullptr;
    if (!a) return JS_EXCEPTION;
    return str_to_js(ctx, godot::String("Vector3i(") + godot::String::num_int64(a->value.x) + ", " +
                              godot::String::num_int64(a->value.y) + ", " + godot::String::num_int64(a->value.z) + ")");
}
const JSCFunctionListEntry kVec3iFuncs[] = {
    JS_CGETSET_MAGIC_DEF("x", vec3i_get, vec3i_set, 0),
    JS_CGETSET_MAGIC_DEF("y", vec3i_get, vec3i_set, 1),
    JS_CGETSET_MAGIC_DEF("z", vec3i_get, vec3i_set, 2),
    JS_CFUNC_DEF("add", 1, vec3i_add),
    JS_CFUNC_DEF("sub", 1, vec3i_sub),
    JS_CFUNC_DEF("equals", 1, vec3i_equals),
    JS_CFUNC_DEF("clone", 0, vec3i_clone),
    JS_CFUNC_DEF("toString", 0, vec3i_to_string),
};

// ============================================================================
// Vector4
// ============================================================================
JSValue vec4_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Vector4 v;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Vector4> *>(JS_GetOpaque(argv[0], ids->builtin_vector4))) {
            v = o->value;
        } else {
            float s = 0.0f;
            if (!to_float(ctx, argv[0], s)) return JS_EXCEPTION;
            v = godot::Vector4(s, s, s, s);
        }
    } else if (argc >= 4) {
        if (!to_float(ctx, argv[0], v.x) || !to_float(ctx, argv[1], v.y) ||
            !to_float(ctx, argv[2], v.z) || !to_float(ctx, argv[3], v.w)) return JS_EXCEPTION;
    }
    return construct_raw(ctx, new_target, ids->builtin_vector4, v);
}
JSValue vec4_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    if (!o) return JS_EXCEPTION;
    float c = (m == 0) ? o->value.x : (m == 1 ? o->value.y : (m == 2 ? o->value.z : o->value.w));
    return JS_NewFloat64(ctx, c);
}
JSValue vec4_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    if (!o) return JS_EXCEPTION;
    float f = 0.0f;
    if (!to_float(ctx, val, f)) return JS_EXCEPTION;
    if (m == 0) o->value.x = f; else if (m == 1) o->value.y = f; else if (m == 2) o->value.z = f; else o->value.w = f;
    return JS_UNDEFINED;
}
JSValue vec4_add(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Vector4>(ctx, argv[0], ids->builtin_vector4, "Vector4");
    return b ? wrap_raw(ctx, ids->builtin_vector4, a->value + b->value) : JS_EXCEPTION;
}
JSValue vec4_sub(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Vector4>(ctx, argv[0], ids->builtin_vector4, "Vector4");
    return b ? wrap_raw(ctx, ids->builtin_vector4, a->value - b->value) : JS_EXCEPTION;
}
JSValue vec4_dot(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Vector4>(ctx, argv[0], ids->builtin_vector4, "Vector4");
    return b ? JS_NewFloat64(ctx, a->value.dot(b->value)) : JS_EXCEPTION;
}
JSValue vec4_normalized(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    return a ? wrap_raw(ctx, ids->builtin_vector4, a->value.normalized()) : JS_EXCEPTION;
}
JSValue vec4_length(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    return a ? JS_NewFloat64(ctx, a->value.length()) : JS_EXCEPTION;
}
JSValue vec4_lerp(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    if (!a || argc < 2) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Vector4>(ctx, argv[0], ids->builtin_vector4, "Vector4");
    float w = 0.0f;
    if (!b || !to_float(ctx, argv[1], w)) return JS_EXCEPTION;
    return wrap_raw(ctx, ids->builtin_vector4, a->value.lerp(b->value, w));
}
JSValue vec4_equals(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    if (!a) return JS_EXCEPTION;
    auto *b = (argc >= 1) ? static_cast<ExtOpaque<godot::Vector4> *>(JS_GetOpaque(argv[0], ids->builtin_vector4)) : nullptr;
    return JS_NewBool(ctx, b && a->value.is_equal_approx(b->value));
}
JSValue vec4_clone(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4>(ctx, tv, ids->builtin_vector4, "Vector4") : nullptr;
    return a ? wrap_raw(ctx, ids->builtin_vector4, a->value) : JS_EXCEPTION;
}
const JSCFunctionListEntry kVec4Funcs[] = {
    JS_CGETSET_MAGIC_DEF("x", vec4_get, vec4_set, 0),
    JS_CGETSET_MAGIC_DEF("y", vec4_get, vec4_set, 1),
    JS_CGETSET_MAGIC_DEF("z", vec4_get, vec4_set, 2),
    JS_CGETSET_MAGIC_DEF("w", vec4_get, vec4_set, 3),
    JS_CFUNC_DEF("add", 1, vec4_add),
    JS_CFUNC_DEF("sub", 1, vec4_sub),
    JS_CFUNC_DEF("dot", 1, vec4_dot),
    JS_CFUNC_DEF("normalized", 0, vec4_normalized),
    JS_CFUNC_DEF("length", 0, vec4_length),
    JS_CFUNC_DEF("lerp", 2, vec4_lerp),
    JS_CFUNC_DEF("equals", 1, vec4_equals),
    JS_CFUNC_DEF("clone", 0, vec4_clone),
};

// ============================================================================
// Vector4i
// ============================================================================
JSValue vec4i_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Vector4i v;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Vector4i> *>(JS_GetOpaque(argv[0], ids->builtin_vector4i))) {
            v = o->value;
        } else {
            int32_t s = 0;
            if (!to_i32(ctx, argv[0], s)) return JS_EXCEPTION;
            v = godot::Vector4i(s, s, s, s);
        }
    } else if (argc >= 4) {
        if (!to_i32(ctx, argv[0], v.x) || !to_i32(ctx, argv[1], v.y) ||
            !to_i32(ctx, argv[2], v.z) || !to_i32(ctx, argv[3], v.w)) return JS_EXCEPTION;
    }
    return construct_raw(ctx, new_target, ids->builtin_vector4i, v);
}
JSValue vec4i_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Vector4i>(ctx, tv, ids->builtin_vector4i, "Vector4i") : nullptr;
    if (!o) return JS_EXCEPTION;
    int32_t c = (m == 0) ? o->value.x : (m == 1 ? o->value.y : (m == 2 ? o->value.z : o->value.w));
    return JS_NewInt32(ctx, c);
}
JSValue vec4i_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Vector4i>(ctx, tv, ids->builtin_vector4i, "Vector4i") : nullptr;
    if (!o) return JS_EXCEPTION;
    int32_t v = 0;
    if (!to_i32(ctx, val, v)) return JS_EXCEPTION;
    if (m == 0) o->value.x = v; else if (m == 1) o->value.y = v; else if (m == 2) o->value.z = v; else o->value.w = v;
    return JS_UNDEFINED;
}
JSValue vec4i_add(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4i>(ctx, tv, ids->builtin_vector4i, "Vector4i") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Vector4i>(ctx, argv[0], ids->builtin_vector4i, "Vector4i");
    return b ? wrap_raw(ctx, ids->builtin_vector4i, a->value + b->value) : JS_EXCEPTION;
}
JSValue vec4i_equals(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Vector4i>(ctx, tv, ids->builtin_vector4i, "Vector4i") : nullptr;
    if (!a) return JS_EXCEPTION;
    auto *b = (argc >= 1) ? static_cast<ExtOpaque<godot::Vector4i> *>(JS_GetOpaque(argv[0], ids->builtin_vector4i)) : nullptr;
    return JS_NewBool(ctx, b && a->value == b->value);
}
const JSCFunctionListEntry kVec4iFuncs[] = {
    JS_CGETSET_MAGIC_DEF("x", vec4i_get, vec4i_set, 0),
    JS_CGETSET_MAGIC_DEF("y", vec4i_get, vec4i_set, 1),
    JS_CGETSET_MAGIC_DEF("z", vec4i_get, vec4i_set, 2),
    JS_CGETSET_MAGIC_DEF("w", vec4i_get, vec4i_set, 3),
    JS_CFUNC_DEF("add", 1, vec4i_add),
    JS_CFUNC_DEF("equals", 1, vec4i_equals),
};

// ============================================================================
// Rect2 & Rect2i
// ============================================================================
JSValue rect2_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Rect2 r;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Rect2> *>(JS_GetOpaque(argv[0], ids->builtin_rect2))) r = o->value;
    } else if (argc == 2) {
        auto *p = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(argv[0], ids->builtin_vector2));
        auto *s = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(argv[1], ids->builtin_vector2));
        if (!p || !s) return JS_ThrowTypeError(ctx, "Rect2(position, size) expects Vector2 arguments");
        r = godot::Rect2(p->value, s->value);
    } else if (argc >= 4) {
        float x, y, w, h;
        if (!to_float(ctx, argv[0], x) || !to_float(ctx, argv[1], y) ||
            !to_float(ctx, argv[2], w) || !to_float(ctx, argv[3], h)) return JS_EXCEPTION;
        r = godot::Rect2(x, y, w, h);
    }
    return construct_raw(ctx, new_target, ids->builtin_rect2, r);
}
JSValue rect2_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Rect2>(ctx, tv, ids->builtin_rect2, "Rect2") : nullptr;
    if (!o) return JS_EXCEPTION;
    return wrap_vector2(get_ctx_impl(ctx), m == 0 ? o->value.position : o->value.size);
}
JSValue rect2_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Rect2>(ctx, tv, ids->builtin_rect2, "Rect2") : nullptr;
    if (!o) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(val, ids->builtin_vector2));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector2");
    if (m == 0) o->value.position = v->value; else o->value.size = v->value;
    return JS_UNDEFINED;
}
JSValue rect2_get_area(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Rect2>(ctx, tv, ids->builtin_rect2, "Rect2") : nullptr;
    return o ? JS_NewFloat64(ctx, o->value.get_area()) : JS_EXCEPTION;
}
JSValue rect2_has_point(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Rect2>(ctx, tv, ids->builtin_rect2, "Rect2") : nullptr;
    if (!o || argc < 1) return JS_EXCEPTION;
    auto *p = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(argv[0], ids->builtin_vector2));
    if (!p) return JS_ThrowTypeError(ctx, "Expected Vector2");
    return JS_NewBool(ctx, o->value.has_point(p->value));
}
JSValue rect2_intersects(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Rect2>(ctx, tv, ids->builtin_rect2, "Rect2") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Rect2>(ctx, argv[0], ids->builtin_rect2, "Rect2");
    return b ? JS_NewBool(ctx, a->value.intersects(b->value)) : JS_EXCEPTION;
}
JSValue rect2_merge(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Rect2>(ctx, tv, ids->builtin_rect2, "Rect2") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Rect2>(ctx, argv[0], ids->builtin_rect2, "Rect2");
    return b ? wrap_raw(ctx, ids->builtin_rect2, a->value.merge(b->value)) : JS_EXCEPTION;
}
JSValue rect2_grow(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Rect2>(ctx, tv, ids->builtin_rect2, "Rect2") : nullptr;
    float amt = 0.0f;
    if (!a || argc < 1 || !to_float(ctx, argv[0], amt)) return JS_EXCEPTION;
    return wrap_raw(ctx, ids->builtin_rect2, a->value.grow(amt));
}
JSValue rect2_equals(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Rect2>(ctx, tv, ids->builtin_rect2, "Rect2") : nullptr;
    if (!a) return JS_EXCEPTION;
    auto *b = (argc >= 1) ? static_cast<ExtOpaque<godot::Rect2> *>(JS_GetOpaque(argv[0], ids->builtin_rect2)) : nullptr;
    return JS_NewBool(ctx, b && a->value.is_equal_approx(b->value));
}
const JSCFunctionListEntry kRect2Funcs[] = {
    JS_CGETSET_MAGIC_DEF("position", rect2_get, rect2_set, 0),
    JS_CGETSET_MAGIC_DEF("size", rect2_get, rect2_set, 1),
    JS_CFUNC_DEF("get_area", 0, rect2_get_area),
    JS_CFUNC_DEF("has_point", 1, rect2_has_point),
    JS_CFUNC_DEF("intersects", 1, rect2_intersects),
    JS_CFUNC_DEF("merge", 1, rect2_merge),
    JS_CFUNC_DEF("grow", 1, rect2_grow),
    JS_CFUNC_DEF("equals", 1, rect2_equals),
};

JSValue rect2i_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Rect2i r;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Rect2i> *>(JS_GetOpaque(argv[0], ids->builtin_rect2i))) r = o->value;
    } else if (argc == 2) {
        auto *p = static_cast<ExtOpaque<godot::Vector2i> *>(JS_GetOpaque(argv[0], ids->builtin_vector2i));
        auto *s = static_cast<ExtOpaque<godot::Vector2i> *>(JS_GetOpaque(argv[1], ids->builtin_vector2i));
        if (!p || !s) return JS_ThrowTypeError(ctx, "Rect2i(position, size) expects Vector2i arguments");
        r = godot::Rect2i(p->value, s->value);
    } else if (argc >= 4) {
        int32_t x, y, w, h;
        if (!to_i32(ctx, argv[0], x) || !to_i32(ctx, argv[1], y) ||
            !to_i32(ctx, argv[2], w) || !to_i32(ctx, argv[3], h)) return JS_EXCEPTION;
        r = godot::Rect2i(x, y, w, h);
    }
    return construct_raw(ctx, new_target, ids->builtin_rect2i, r);
}
JSValue rect2i_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Rect2i>(ctx, tv, ids->builtin_rect2i, "Rect2i") : nullptr;
    if (!o) return JS_EXCEPTION;
    return wrap_vector2i(get_ctx_impl(ctx), m == 0 ? o->value.position : o->value.size);
}
JSValue rect2i_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Rect2i>(ctx, tv, ids->builtin_rect2i, "Rect2i") : nullptr;
    if (!o) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector2i> *>(JS_GetOpaque(val, ids->builtin_vector2i));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector2i");
    if (m == 0) o->value.position = v->value; else o->value.size = v->value;
    return JS_UNDEFINED;
}
JSValue rect2i_get_area(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Rect2i>(ctx, tv, ids->builtin_rect2i, "Rect2i") : nullptr;
    return o ? JS_NewInt32(ctx, o->value.get_area()) : JS_EXCEPTION;
}
JSValue rect2i_has_point(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Rect2i>(ctx, tv, ids->builtin_rect2i, "Rect2i") : nullptr;
    if (!o || argc < 1) return JS_EXCEPTION;
    auto *p = static_cast<ExtOpaque<godot::Vector2i> *>(JS_GetOpaque(argv[0], ids->builtin_vector2i));
    if (!p) return JS_ThrowTypeError(ctx, "Expected Vector2i");
    return JS_NewBool(ctx, o->value.has_point(p->value));
}
JSValue rect2i_equals(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Rect2i>(ctx, tv, ids->builtin_rect2i, "Rect2i") : nullptr;
    if (!a) return JS_EXCEPTION;
    auto *b = (argc >= 1) ? static_cast<ExtOpaque<godot::Rect2i> *>(JS_GetOpaque(argv[0], ids->builtin_rect2i)) : nullptr;
    return JS_NewBool(ctx, b && a->value == b->value);
}
const JSCFunctionListEntry kRect2iFuncs[] = {
    JS_CGETSET_MAGIC_DEF("position", rect2i_get, rect2i_set, 0),
    JS_CGETSET_MAGIC_DEF("size", rect2i_get, rect2i_set, 1),
    JS_CFUNC_DEF("get_area", 0, rect2i_get_area),
    JS_CFUNC_DEF("has_point", 1, rect2i_has_point),
    JS_CFUNC_DEF("equals", 1, rect2i_equals),
};

// ============================================================================
// Quaternion
// ============================================================================
JSValue quat_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Quaternion q;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Quaternion> *>(JS_GetOpaque(argv[0], ids->builtin_quaternion))) {
            q = o->value;
        } else if (auto *b = static_cast<ExtOpaque<godot::Basis> *>(JS_GetOpaque(argv[0], ids->builtin_basis))) {
            q = b->value.get_quaternion();
        }
    } else if (argc == 2) {
        auto *axis = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
        float angle = 0.0f;
        if (!axis || !to_float(ctx, argv[1], angle)) return JS_ThrowTypeError(ctx, "Quaternion(axis, angle) expects (Vector3, number)");
        q = godot::Quaternion(axis->value, angle);
    } else if (argc >= 4) {
        if (!to_float(ctx, argv[0], q.x) || !to_float(ctx, argv[1], q.y) ||
            !to_float(ctx, argv[2], q.z) || !to_float(ctx, argv[3], q.w)) return JS_EXCEPTION;
    }
    return construct_raw(ctx, new_target, ids->builtin_quaternion, q);
}
JSValue quat_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Quaternion>(ctx, tv, ids->builtin_quaternion, "Quaternion") : nullptr;
    if (!o) return JS_EXCEPTION;
    float c = (m == 0) ? o->value.x : (m == 1 ? o->value.y : (m == 2 ? o->value.z : o->value.w));
    return JS_NewFloat64(ctx, c);
}
JSValue quat_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Quaternion>(ctx, tv, ids->builtin_quaternion, "Quaternion") : nullptr;
    if (!o) return JS_EXCEPTION;
    float f = 0.0f;
    if (!to_float(ctx, val, f)) return JS_EXCEPTION;
    if (m == 0) o->value.x = f; else if (m == 1) o->value.y = f; else if (m == 2) o->value.z = f; else o->value.w = f;
    return JS_UNDEFINED;
}
JSValue quat_mul(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Quaternion>(ctx, tv, ids->builtin_quaternion, "Quaternion") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    if (auto *b = static_cast<ExtOpaque<godot::Quaternion> *>(JS_GetOpaque(argv[0], ids->builtin_quaternion)))
        return wrap_raw(ctx, ids->builtin_quaternion, a->value * b->value);
    if (auto *v = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3)))
        return wrap_vector3(get_ctx_impl(ctx), a->value.xform(v->value));
    return JS_ThrowTypeError(ctx, "Quaternion.mul expects Quaternion or Vector3");
}
JSValue quat_inverse(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Quaternion>(ctx, tv, ids->builtin_quaternion, "Quaternion") : nullptr;
    return a ? wrap_raw(ctx, ids->builtin_quaternion, a->value.inverse()) : JS_EXCEPTION;
}
JSValue quat_normalized(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Quaternion>(ctx, tv, ids->builtin_quaternion, "Quaternion") : nullptr;
    return a ? wrap_raw(ctx, ids->builtin_quaternion, a->value.normalized()) : JS_EXCEPTION;
}
JSValue quat_slerp(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Quaternion>(ctx, tv, ids->builtin_quaternion, "Quaternion") : nullptr;
    if (!a || argc < 2) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::Quaternion>(ctx, argv[0], ids->builtin_quaternion, "Quaternion");
    float w = 0.0f;
    if (!b || !to_float(ctx, argv[1], w)) return JS_EXCEPTION;
    return wrap_raw(ctx, ids->builtin_quaternion, a->value.slerp(b->value, w));
}
JSValue quat_get_euler(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Quaternion>(ctx, tv, ids->builtin_quaternion, "Quaternion") : nullptr;
    return a ? wrap_vector3(get_ctx_impl(ctx), a->value.get_euler()) : JS_EXCEPTION;
}
JSValue quat_equals(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::Quaternion>(ctx, tv, ids->builtin_quaternion, "Quaternion") : nullptr;
    if (!a) return JS_EXCEPTION;
    auto *b = (argc >= 1) ? static_cast<ExtOpaque<godot::Quaternion> *>(JS_GetOpaque(argv[0], ids->builtin_quaternion)) : nullptr;
    return JS_NewBool(ctx, b && a->value.is_equal_approx(b->value));
}
const JSCFunctionListEntry kQuatFuncs[] = {
    JS_CGETSET_MAGIC_DEF("x", quat_get, quat_set, 0),
    JS_CGETSET_MAGIC_DEF("y", quat_get, quat_set, 1),
    JS_CGETSET_MAGIC_DEF("z", quat_get, quat_set, 2),
    JS_CGETSET_MAGIC_DEF("w", quat_get, quat_set, 3),
    JS_CFUNC_DEF("mul", 1, quat_mul),
    JS_CFUNC_DEF("inverse", 0, quat_inverse),
    JS_CFUNC_DEF("normalized", 0, quat_normalized),
    JS_CFUNC_DEF("slerp", 2, quat_slerp),
    JS_CFUNC_DEF("get_euler", 0, quat_get_euler),
    JS_CFUNC_DEF("equals", 1, quat_equals),
};

// ============================================================================
// Basis
// ============================================================================
JSValue basis_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Basis b;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Basis> *>(JS_GetOpaque(argv[0], ids->builtin_basis))) b = o->value;
        else if (auto *q = static_cast<ExtOpaque<godot::Quaternion> *>(JS_GetOpaque(argv[0], ids->builtin_quaternion))) b = godot::Basis(q->value);
    } else if (argc == 2) {
        auto *axis = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
        float angle = 0.0f;
        if (!axis || !to_float(ctx, argv[1], angle)) return JS_ThrowTypeError(ctx, "Basis(axis, angle) expects (Vector3, number)");
        b = godot::Basis(axis->value, angle);
    } else if (argc >= 3) {
        auto *x = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
        auto *y = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[1], ids->builtin_vector3));
        auto *z = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[2], ids->builtin_vector3));
        if (!x || !y || !z) return JS_ThrowTypeError(ctx, "Basis(x, y, z) expects Vector3 arguments");
        b = godot::Basis(x->value, y->value, z->value);
    }
    return construct_raw(ctx, new_target, ids->builtin_basis, b);
}
JSValue basis_get_axis(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Basis>(ctx, tv, ids->builtin_basis, "Basis") : nullptr;
    if (!o) return JS_EXCEPTION;
    return wrap_vector3(get_ctx_impl(ctx), o->value.get_column(m));
}
JSValue basis_set_axis(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Basis>(ctx, tv, ids->builtin_basis, "Basis") : nullptr;
    if (!o) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(val, ids->builtin_vector3));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector3");
    o->value.set_column(m, v->value);
    return JS_UNDEFINED;
}
JSValue basis_inverse(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Basis>(ctx, tv, ids->builtin_basis, "Basis") : nullptr;
    return o ? wrap_raw(ctx, ids->builtin_basis, o->value.inverse()) : JS_EXCEPTION;
}
JSValue basis_transposed(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Basis>(ctx, tv, ids->builtin_basis, "Basis") : nullptr;
    return o ? wrap_raw(ctx, ids->builtin_basis, o->value.transposed()) : JS_EXCEPTION;
}
JSValue basis_determinant(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Basis>(ctx, tv, ids->builtin_basis, "Basis") : nullptr;
    return o ? JS_NewFloat64(ctx, o->value.determinant()) : JS_EXCEPTION;
}
JSValue basis_get_scale(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Basis>(ctx, tv, ids->builtin_basis, "Basis") : nullptr;
    return o ? wrap_vector3(get_ctx_impl(ctx), o->value.get_scale()) : JS_EXCEPTION;
}
JSValue basis_xform(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Basis>(ctx, tv, ids->builtin_basis, "Basis") : nullptr;
    if (!o || argc < 1) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector3");
    return wrap_vector3(get_ctx_impl(ctx), o->value.xform(v->value));
}
const JSCFunctionListEntry kBasisFuncs[] = {
    JS_CGETSET_MAGIC_DEF("x", basis_get_axis, basis_set_axis, 0),
    JS_CGETSET_MAGIC_DEF("y", basis_get_axis, basis_set_axis, 1),
    JS_CGETSET_MAGIC_DEF("z", basis_get_axis, basis_set_axis, 2),
    JS_CFUNC_DEF("inverse", 0, basis_inverse),
    JS_CFUNC_DEF("transposed", 0, basis_transposed),
    JS_CFUNC_DEF("determinant", 0, basis_determinant),
    JS_CFUNC_DEF("get_scale", 0, basis_get_scale),
    JS_CFUNC_DEF("xform", 1, basis_xform),
};

// ============================================================================
// Transform2D
// ============================================================================
JSValue t2d_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Transform2D t;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Transform2D> *>(JS_GetOpaque(argv[0], ids->builtin_transform2d))) t = o->value;
    } else if (argc == 2) {
        float rot = 0.0f;
        auto *pos = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(argv[1], ids->builtin_vector2));
        if (!to_float(ctx, argv[0], rot) || !pos) return JS_ThrowTypeError(ctx, "Transform2D(rotation, position) expects (number, Vector2)");
        t = godot::Transform2D(rot, pos->value);
    } else if (argc >= 3) {
        auto *x = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(argv[0], ids->builtin_vector2));
        auto *y = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(argv[1], ids->builtin_vector2));
        auto *o = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(argv[2], ids->builtin_vector2));
        if (!x || !y || !o) return JS_ThrowTypeError(ctx, "Transform2D(x, y, origin) expects Vector2 arguments");
        t = godot::Transform2D(x->value.x, x->value.y, y->value.x, y->value.y, o->value.x, o->value.y);
    }
    return construct_raw(ctx, new_target, ids->builtin_transform2d, t);
}
JSValue t2d_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform2D>(ctx, tv, ids->builtin_transform2d, "Transform2D") : nullptr;
    if (!o) return JS_EXCEPTION;
    return wrap_vector2(get_ctx_impl(ctx), o->value.columns[m]);
}
JSValue t2d_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform2D>(ctx, tv, ids->builtin_transform2d, "Transform2D") : nullptr;
    if (!o) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(val, ids->builtin_vector2));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector2");
    o->value.columns[m] = v->value;
    return JS_UNDEFINED;
}
JSValue t2d_translated(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform2D>(ctx, tv, ids->builtin_transform2d, "Transform2D") : nullptr;
    if (!o || argc < 1) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(argv[0], ids->builtin_vector2));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector2");
    return wrap_raw(ctx, ids->builtin_transform2d, o->value.translated(v->value));
}
JSValue t2d_rotated(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform2D>(ctx, tv, ids->builtin_transform2d, "Transform2D") : nullptr;
    float r = 0.0f;
    if (!o || argc < 1 || !to_float(ctx, argv[0], r)) return JS_EXCEPTION;
    return wrap_raw(ctx, ids->builtin_transform2d, o->value.rotated(r));
}
JSValue t2d_xform(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform2D>(ctx, tv, ids->builtin_transform2d, "Transform2D") : nullptr;
    if (!o || argc < 1) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector2> *>(JS_GetOpaque(argv[0], ids->builtin_vector2));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector2");
    return wrap_vector2(get_ctx_impl(ctx), o->value.xform(v->value));
}
JSValue t2d_get_rotation(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform2D>(ctx, tv, ids->builtin_transform2d, "Transform2D") : nullptr;
    return o ? JS_NewFloat64(ctx, o->value.get_rotation()) : JS_EXCEPTION;
}
JSValue t2d_affine_inverse(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform2D>(ctx, tv, ids->builtin_transform2d, "Transform2D") : nullptr;
    return o ? wrap_raw(ctx, ids->builtin_transform2d, o->value.affine_inverse()) : JS_EXCEPTION;
}
const JSCFunctionListEntry kT2dFuncs[] = {
    JS_CGETSET_MAGIC_DEF("x", t2d_get, t2d_set, 0),
    JS_CGETSET_MAGIC_DEF("y", t2d_get, t2d_set, 1),
    JS_CGETSET_MAGIC_DEF("origin", t2d_get, t2d_set, 2),
    JS_CFUNC_DEF("translated", 1, t2d_translated),
    JS_CFUNC_DEF("rotated", 1, t2d_rotated),
    JS_CFUNC_DEF("xform", 1, t2d_xform),
    JS_CFUNC_DEF("get_rotation", 0, t2d_get_rotation),
    JS_CFUNC_DEF("affine_inverse", 0, t2d_affine_inverse),
};

// ============================================================================
// Transform3D
// ============================================================================
JSValue t3d_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Transform3D t;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Transform3D> *>(JS_GetOpaque(argv[0], ids->builtin_transform3d))) t = o->value;
    } else if (argc >= 2) {
        auto *b = static_cast<ExtOpaque<godot::Basis> *>(JS_GetOpaque(argv[0], ids->builtin_basis));
        auto *o = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[1], ids->builtin_vector3));
        if (!b || !o) return JS_ThrowTypeError(ctx, "Transform3D(basis, origin) expects (Basis, Vector3)");
        t = godot::Transform3D(b->value, o->value);
    }
    return construct_raw(ctx, new_target, ids->builtin_transform3d, t);
}
JSValue t3d_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform3D>(ctx, tv, ids->builtin_transform3d, "Transform3D") : nullptr;
    if (!o) return JS_EXCEPTION;
    return m == 0 ? wrap_basis(get_ctx_impl(ctx), o->value.basis) : wrap_vector3(get_ctx_impl(ctx), o->value.origin);
}
JSValue t3d_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform3D>(ctx, tv, ids->builtin_transform3d, "Transform3D") : nullptr;
    if (!o) return JS_EXCEPTION;
    if (m == 0) {
        auto *b = static_cast<ExtOpaque<godot::Basis> *>(JS_GetOpaque(val, ids->builtin_basis));
        if (!b) return JS_ThrowTypeError(ctx, "Expected Basis");
        o->value.basis = b->value;
    } else {
        auto *v = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(val, ids->builtin_vector3));
        if (!v) return JS_ThrowTypeError(ctx, "Expected Vector3");
        o->value.origin = v->value;
    }
    return JS_UNDEFINED;
}
JSValue t3d_translated(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform3D>(ctx, tv, ids->builtin_transform3d, "Transform3D") : nullptr;
    if (!o || argc < 1) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector3");
    return wrap_raw(ctx, ids->builtin_transform3d, o->value.translated(v->value));
}
JSValue t3d_xform(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform3D>(ctx, tv, ids->builtin_transform3d, "Transform3D") : nullptr;
    if (!o || argc < 1) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector3");
    return wrap_vector3(get_ctx_impl(ctx), o->value.xform(v->value));
}
JSValue t3d_affine_inverse(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Transform3D>(ctx, tv, ids->builtin_transform3d, "Transform3D") : nullptr;
    return o ? wrap_raw(ctx, ids->builtin_transform3d, o->value.affine_inverse()) : JS_EXCEPTION;
}
const JSCFunctionListEntry kT3dFuncs[] = {
    JS_CGETSET_MAGIC_DEF("basis", t3d_get, t3d_set, 0),
    JS_CGETSET_MAGIC_DEF("origin", t3d_get, t3d_set, 1),
    JS_CFUNC_DEF("translated", 1, t3d_translated),
    JS_CFUNC_DEF("xform", 1, t3d_xform),
    JS_CFUNC_DEF("affine_inverse", 0, t3d_affine_inverse),
};

// ============================================================================
// Plane
// ============================================================================
JSValue plane_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::Plane p;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::Plane> *>(JS_GetOpaque(argv[0], ids->builtin_plane))) p = o->value;
    } else if (argc == 2) {
        auto *n = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
        float d = 0.0f;
        if (!n || !to_float(ctx, argv[1], d)) return JS_ThrowTypeError(ctx, "Plane(normal, d) expects (Vector3, number)");
        p = godot::Plane(n->value, d);
    } else if (argc >= 4) {
        float a, b, c, d;
        if (!to_float(ctx, argv[0], a) || !to_float(ctx, argv[1], b) ||
            !to_float(ctx, argv[2], c) || !to_float(ctx, argv[3], d)) return JS_EXCEPTION;
        p = godot::Plane(a, b, c, d);
    }
    return construct_raw(ctx, new_target, ids->builtin_plane, p);
}
JSValue plane_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Plane>(ctx, tv, ids->builtin_plane, "Plane") : nullptr;
    if (!o) return JS_EXCEPTION;
    return m == 0 ? wrap_vector3(get_ctx_impl(ctx), o->value.normal) : JS_NewFloat64(ctx, o->value.d);
}
JSValue plane_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Plane>(ctx, tv, ids->builtin_plane, "Plane") : nullptr;
    if (!o) return JS_EXCEPTION;
    if (m == 0) {
        auto *v = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(val, ids->builtin_vector3));
        if (!v) return JS_ThrowTypeError(ctx, "Expected Vector3");
        o->value.normal = v->value;
    } else {
        float d = 0.0f;
        if (!to_float(ctx, val, d)) return JS_EXCEPTION;
        o->value.d = d;
    }
    return JS_UNDEFINED;
}
JSValue plane_distance_to(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Plane>(ctx, tv, ids->builtin_plane, "Plane") : nullptr;
    if (!o || argc < 1) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector3");
    return JS_NewFloat64(ctx, o->value.distance_to(v->value));
}
JSValue plane_normalized(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::Plane>(ctx, tv, ids->builtin_plane, "Plane") : nullptr;
    return o ? wrap_raw(ctx, ids->builtin_plane, o->value.normalized()) : JS_EXCEPTION;
}
const JSCFunctionListEntry kPlaneFuncs[] = {
    JS_CGETSET_MAGIC_DEF("normal", plane_get, plane_set, 0),
    JS_CGETSET_MAGIC_DEF("d", plane_get, plane_set, 1),
    JS_CFUNC_DEF("distance_to", 1, plane_distance_to),
    JS_CFUNC_DEF("normalized", 0, plane_normalized),
};

// ============================================================================
// AABB
// ============================================================================
JSValue aabb_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    if (!ids) return JS_ThrowInternalError(ctx, "Invalid JSContext");
    godot::AABB a;
    if (argc == 1) {
        if (auto *o = static_cast<ExtOpaque<godot::AABB> *>(JS_GetOpaque(argv[0], ids->builtin_aabb))) a = o->value;
    } else if (argc >= 2) {
        auto *p = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
        auto *s = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[1], ids->builtin_vector3));
        if (!p || !s) return JS_ThrowTypeError(ctx, "AABB(position, size) expects Vector3 arguments");
        a = godot::AABB(p->value, s->value);
    }
    return construct_raw(ctx, new_target, ids->builtin_aabb, a);
}
JSValue aabb_get(::JSContext *ctx, JSValueConst tv, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::AABB>(ctx, tv, ids->builtin_aabb, "AABB") : nullptr;
    if (!o) return JS_EXCEPTION;
    return wrap_vector3(get_ctx_impl(ctx), m == 0 ? o->value.position : o->value.size);
}
JSValue aabb_set(::JSContext *ctx, JSValueConst tv, JSValueConst val, int m) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::AABB>(ctx, tv, ids->builtin_aabb, "AABB") : nullptr;
    if (!o) return JS_EXCEPTION;
    auto *v = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(val, ids->builtin_vector3));
    if (!v) return JS_ThrowTypeError(ctx, "Expected Vector3");
    if (m == 0) o->value.position = v->value; else o->value.size = v->value;
    return JS_UNDEFINED;
}
JSValue aabb_get_volume(::JSContext *ctx, JSValueConst tv, int, JSValueConst *) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::AABB>(ctx, tv, ids->builtin_aabb, "AABB") : nullptr;
    return o ? JS_NewFloat64(ctx, o->value.get_volume()) : JS_EXCEPTION;
}
JSValue aabb_has_point(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *o = ids ? get_opaque_checked<godot::AABB>(ctx, tv, ids->builtin_aabb, "AABB") : nullptr;
    if (!o || argc < 1) return JS_EXCEPTION;
    auto *p = static_cast<ExtOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3));
    if (!p) return JS_ThrowTypeError(ctx, "Expected Vector3");
    return JS_NewBool(ctx, o->value.has_point(p->value));
}
JSValue aabb_intersects(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::AABB>(ctx, tv, ids->builtin_aabb, "AABB") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::AABB>(ctx, argv[0], ids->builtin_aabb, "AABB");
    return b ? JS_NewBool(ctx, a->value.intersects(b->value)) : JS_EXCEPTION;
}
JSValue aabb_merge(::JSContext *ctx, JSValueConst tv, int argc, JSValueConst *argv) {
    const auto *ids = get_ids(ctx);
    auto *a = ids ? get_opaque_checked<godot::AABB>(ctx, tv, ids->builtin_aabb, "AABB") : nullptr;
    if (!a || argc < 1) return JS_EXCEPTION;
    auto *b = get_opaque_checked<godot::AABB>(ctx, argv[0], ids->builtin_aabb, "AABB");
    return b ? wrap_raw(ctx, ids->builtin_aabb, a->value.merge(b->value)) : JS_EXCEPTION;
}
const JSCFunctionListEntry kAabbFuncs[] = {
    JS_CGETSET_MAGIC_DEF("position", aabb_get, aabb_set, 0),
    JS_CGETSET_MAGIC_DEF("size", aabb_get, aabb_set, 1),
    JS_CFUNC_DEF("get_volume", 0, aabb_get_volume),
    JS_CFUNC_DEF("has_point", 1, aabb_has_point),
    JS_CFUNC_DEF("intersects", 1, aabb_intersects),
    JS_CFUNC_DEF("merge", 1, aabb_merge),
};

#define DEFINE_EXT_CLASS_DEF(VarName, JsName) \
    const JSClassDef VarName = { JsName, &ext_finalizer, nullptr, nullptr, nullptr }

DEFINE_EXT_CLASS_DEF(kVec2iDef, "Vector2i");
DEFINE_EXT_CLASS_DEF(kVec3iDef, "Vector3i");
DEFINE_EXT_CLASS_DEF(kVec4Def, "Vector4");
DEFINE_EXT_CLASS_DEF(kVec4iDef, "Vector4i");
DEFINE_EXT_CLASS_DEF(kRect2Def, "Rect2");
DEFINE_EXT_CLASS_DEF(kRect2iDef, "Rect2i");
DEFINE_EXT_CLASS_DEF(kQuatDef, "Quaternion");
DEFINE_EXT_CLASS_DEF(kBasisDef, "Basis");
DEFINE_EXT_CLASS_DEF(kT2dDef, "Transform2D");
DEFINE_EXT_CLASS_DEF(kT3dDef, "Transform3D");
DEFINE_EXT_CLASS_DEF(kPlaneDef, "Plane");
DEFINE_EXT_CLASS_DEF(kAabbDef, "AABB");

template <typename T>
JSValue wrap_ext_helper(JSContextImpl *ctx_impl, JSClassID cid, const char *name, const T &v) {
    if (!ctx_impl || ctx_impl->is_disposed() || !ctx_impl->runtime_impl()) return JS_UNDEFINED;
    register_classes_on_runtime(ctx_impl->runtime_impl()->raw_runtime(), ctx_impl->runtime_impl()->class_ids());
    ensure_ext_proto(ctx_impl, cid, name);
    return wrap_raw(ctx_impl->raw_context(), cid, v);
}

} // namespace

JSValue wrap_vector2i(JSContextImpl *c, const godot::Vector2i &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_vector2i, "Vector2i", v); }
JSValue wrap_vector3i(JSContextImpl *c, const godot::Vector3i &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_vector3i, "Vector3i", v); }
JSValue wrap_vector4(JSContextImpl *c, const godot::Vector4 &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_vector4, "Vector4", v); }
JSValue wrap_vector4i(JSContextImpl *c, const godot::Vector4i &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_vector4i, "Vector4i", v); }
JSValue wrap_rect2(JSContextImpl *c, const godot::Rect2 &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_rect2, "Rect2", v); }
JSValue wrap_rect2i(JSContextImpl *c, const godot::Rect2i &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_rect2i, "Rect2i", v); }
JSValue wrap_quaternion(JSContextImpl *c, const godot::Quaternion &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_quaternion, "Quaternion", v); }
JSValue wrap_basis(JSContextImpl *c, const godot::Basis &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_basis, "Basis", v); }
JSValue wrap_transform2d(JSContextImpl *c, const godot::Transform2D &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_transform2d, "Transform2D", v); }
JSValue wrap_transform3d(JSContextImpl *c, const godot::Transform3D &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_transform3d, "Transform3D", v); }
JSValue wrap_plane(JSContextImpl *c, const godot::Plane &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_plane, "Plane", v); }
JSValue wrap_aabb(JSContextImpl *c, const godot::AABB &v) { return wrap_ext_helper(c, c->runtime_impl()->class_ids().builtin_aabb, "AABB", v); }

namespace detail {

void register_extended_classes_on_runtime(::JSRuntime *raw_rt, const RuntimeClassIDs &ids) {
    auto reg = [raw_rt](JSClassID id, const JSClassDef *def) {
        if (id != JS_INVALID_CLASS_ID && !JS_IsRegisteredClass(raw_rt, id)) {
            JS_NewClass(raw_rt, id, def);
        }
    };
    reg(ids.builtin_vector2i, &kVec2iDef);
    reg(ids.builtin_vector3i, &kVec3iDef);
    reg(ids.builtin_vector4, &kVec4Def);
    reg(ids.builtin_vector4i, &kVec4iDef);
    reg(ids.builtin_rect2, &kRect2Def);
    reg(ids.builtin_rect2i, &kRect2iDef);
    reg(ids.builtin_quaternion, &kQuatDef);
    reg(ids.builtin_basis, &kBasisDef);
    reg(ids.builtin_transform2d, &kT2dDef);
    reg(ids.builtin_transform3d, &kT3dDef);
    reg(ids.builtin_plane, &kPlaneDef);
    reg(ids.builtin_aabb, &kAabbDef);
}

bool install_extended_builtin_type(JSContextImpl *ctx_impl, const godot::String &type_name) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    const RuntimeClassIDs &ids = ctx_impl->runtime_impl()->class_ids();

    if (type_name == "Vector2i") return install_ext_class(raw_ctx, ids.builtin_vector2i, "Vector2i", &vec2i_ctor, 2, kVec2iFuncs, static_cast<int>(std::size(kVec2iFuncs)));
    if (type_name == "Vector3i") return install_ext_class(raw_ctx, ids.builtin_vector3i, "Vector3i", &vec3i_ctor, 3, kVec3iFuncs, static_cast<int>(std::size(kVec3iFuncs)));
    if (type_name == "Vector4") return install_ext_class(raw_ctx, ids.builtin_vector4, "Vector4", &vec4_ctor, 4, kVec4Funcs, static_cast<int>(std::size(kVec4Funcs)));
    if (type_name == "Vector4i") return install_ext_class(raw_ctx, ids.builtin_vector4i, "Vector4i", &vec4i_ctor, 4, kVec4iFuncs, static_cast<int>(std::size(kVec4iFuncs)));
    if (type_name == "Rect2") return install_ext_class(raw_ctx, ids.builtin_rect2, "Rect2", &rect2_ctor, 4, kRect2Funcs, static_cast<int>(std::size(kRect2Funcs)));
    if (type_name == "Rect2i") return install_ext_class(raw_ctx, ids.builtin_rect2i, "Rect2i", &rect2i_ctor, 4, kRect2iFuncs, static_cast<int>(std::size(kRect2iFuncs)));
    if (type_name == "Quaternion") return install_ext_class(raw_ctx, ids.builtin_quaternion, "Quaternion", &quat_ctor, 4, kQuatFuncs, static_cast<int>(std::size(kQuatFuncs)));
    if (type_name == "Basis") return install_ext_class(raw_ctx, ids.builtin_basis, "Basis", &basis_ctor, 3, kBasisFuncs, static_cast<int>(std::size(kBasisFuncs)));
    if (type_name == "Transform2D") return install_ext_class(raw_ctx, ids.builtin_transform2d, "Transform2D", &t2d_ctor, 3, kT2dFuncs, static_cast<int>(std::size(kT2dFuncs)));
    if (type_name == "Transform3D") return install_ext_class(raw_ctx, ids.builtin_transform3d, "Transform3D", &t3d_ctor, 2, kT3dFuncs, static_cast<int>(std::size(kT3dFuncs)));
    if (type_name == "Plane") return install_ext_class(raw_ctx, ids.builtin_plane, "Plane", &plane_ctor, 4, kPlaneFuncs, static_cast<int>(std::size(kPlaneFuncs)));
    if (type_name == "AABB") return install_ext_class(raw_ctx, ids.builtin_aabb, "AABB", &aabb_ctor, 2, kAabbFuncs, static_cast<int>(std::size(kAabbFuncs)));
    return false;
}

void install_all_extended_builtin_types(JSContextImpl *ctx_impl) {
    const char *names[] = {
        "Vector2i", "Vector3i", "Vector4", "Vector4i",
        "Rect2", "Rect2i", "Quaternion", "Basis",
        "Transform2D", "Transform3D", "Plane", "AABB"
    };
    for (const char *n : names) {
        install_builtin_type(ctx_impl, godot::String(n));
    }
}

bool try_unwrap_extended_builtin(JSContextImpl *ctx_impl, JSValueConst val, godot::Variant &r_out) {
    const RuntimeClassIDs &ids = ctx_impl->runtime_impl()->class_ids();
    JSClassID cid = JS_GetClassID(val);
    if (cid == ids.builtin_vector2i) { if (auto *o = static_cast<ExtOpaque<godot::Vector2i> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_vector3i) { if (auto *o = static_cast<ExtOpaque<godot::Vector3i> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_vector4) { if (auto *o = static_cast<ExtOpaque<godot::Vector4> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_vector4i) { if (auto *o = static_cast<ExtOpaque<godot::Vector4i> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_rect2) { if (auto *o = static_cast<ExtOpaque<godot::Rect2> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_rect2i) { if (auto *o = static_cast<ExtOpaque<godot::Rect2i> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_quaternion) { if (auto *o = static_cast<ExtOpaque<godot::Quaternion> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_basis) { if (auto *o = static_cast<ExtOpaque<godot::Basis> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_transform2d) { if (auto *o = static_cast<ExtOpaque<godot::Transform2D> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_transform3d) { if (auto *o = static_cast<ExtOpaque<godot::Transform3D> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_plane) { if (auto *o = static_cast<ExtOpaque<godot::Plane> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    if (cid == ids.builtin_aabb) { if (auto *o = static_cast<ExtOpaque<godot::AABB> *>(JS_GetOpaque(val, cid))) { r_out = o->value; return true; } return false; }
    return false;
}

} // namespace detail
} // namespace gdjs::builtins
