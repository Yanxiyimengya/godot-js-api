#include "builtins/builtin_types.h"

#include <iterator>

namespace gdjs::builtins {

namespace {

template <typename T>
struct BuiltinOpaque {
    T value;
};

void builtin_finalizer(::JSRuntime *rt, JSValue val) {
    JSClassID cid = JS_INVALID_CLASS_ID;
    void *ptr = JS_GetAnyOpaque(val, &cid);
    if (ptr) {
        js_free_rt(rt, ptr);
    }
}

const RuntimeClassIDs *get_class_ids(::JSContext *ctx) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || !ctx_impl->runtime_impl()) {
        return nullptr;
    }
    return &ctx_impl->runtime_impl()->class_ids();
}

bool to_real(::JSContext *ctx, JSValueConst val, godot::real_t &r_out) {
    double d = 0.0;
    if (JS_ToFloat64(ctx, &d, val) < 0) {
        return false;
    }
    r_out = static_cast<godot::real_t>(d);
    return true;
}

bool to_float(::JSContext *ctx, JSValueConst val, float &r_out) {
    double d = 0.0;
    if (JS_ToFloat64(ctx, &d, val) < 0) {
        return false;
    }
    r_out = static_cast<float>(d);
    return true;
}

JSValue godot_string_to_js(::JSContext *ctx, const godot::String &s) {
    godot::CharString utf8 = s.utf8();
    return JS_NewStringLen(ctx, utf8.get_data(), static_cast<size_t>(utf8.length()));
}

template <typename T>
JSValue create_builtin_object(::JSContext *ctx, JSValueConst proto, JSClassID class_id, const T &value) {
    JSValue obj = JS_NewObjectProtoClass(ctx, proto, class_id);
    if (JS_IsException(obj)) {
        return obj;
    }
    auto *opaque = static_cast<BuiltinOpaque<T> *>(js_malloc(ctx, sizeof(BuiltinOpaque<T>)));
    if (!opaque) {
        JS_FreeValue(ctx, obj);
        return JS_ThrowOutOfMemory(ctx);
    }
    opaque->value = value;
    JS_SetOpaque(obj, opaque);
    return obj;
}

template <typename T>
JSValue wrap_builtin_raw(::JSContext *ctx, JSClassID class_id, const T &value) {
    JSValue obj = JS_NewObjectClass(ctx, class_id);
    if (JS_IsException(obj)) {
        return obj;
    }
    auto *opaque = static_cast<BuiltinOpaque<T> *>(js_malloc(ctx, sizeof(BuiltinOpaque<T>)));
    if (!opaque) {
        JS_FreeValue(ctx, obj);
        return JS_ThrowOutOfMemory(ctx);
    }
    opaque->value = value;
    JS_SetOpaque(obj, opaque);
    return obj;
}

template <typename T>
JSValue create_constructed_builtin(::JSContext *ctx, JSValueConst new_target, JSClassID class_id, const T &value) {
    JSValue proto = JS_UNDEFINED;
    if (!JS_IsUndefined(new_target)) {
        proto = JS_GetPropertyStr(ctx, new_target, "prototype");
        if (JS_IsException(proto)) {
            return JS_EXCEPTION;
        }
    }
    if (!JS_IsObject(proto)) {
        JS_FreeValue(ctx, proto);
        proto = JS_GetClassProto(ctx, class_id);
        if (JS_IsException(proto)) {
            return JS_EXCEPTION;
        }
    }
    JSValue obj = create_builtin_object(ctx, proto, class_id, value);
    JS_FreeValue(ctx, proto);
    return obj;
}

// ============================================================================
// Vector2
// ============================================================================

BuiltinOpaque<godot::Vector2> *get_vec2_this(::JSContext *ctx, JSValueConst val, JSClassID *r_cid = nullptr) {
    const RuntimeClassIDs *ids = get_class_ids(ctx);
    if (!ids) {
        JS_ThrowInternalError(ctx, "Missing runtime class IDs");
        return nullptr;
    }
    if (r_cid) {
        *r_cid = ids->builtin_vector2;
    }
    return static_cast<BuiltinOpaque<godot::Vector2> *>(JS_GetOpaque2(ctx, val, ids->builtin_vector2));
}

BuiltinOpaque<godot::Vector2> *get_vec2_arg(::JSContext *ctx, JSValueConst val, JSClassID cid) {
    return static_cast<BuiltinOpaque<godot::Vector2> *>(JS_GetOpaque2(ctx, val, cid));
}

JSValue vec2_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const RuntimeClassIDs *ids = get_class_ids(ctx);
    if (!ids) {
        return JS_ThrowInternalError(ctx, "Missing runtime class IDs");
    }

    godot::Vector2 v;
    if (argc == 0) {
        // Default (0, 0)
    } else if (argc == 1) {
        if (auto *other = static_cast<BuiltinOpaque<godot::Vector2> *>(JS_GetOpaque(argv[0], ids->builtin_vector2))) {
            v = other->value;
        } else if (!JS_IsUndefined(argv[0])) {
            if (!to_real(ctx, argv[0], v.x)) {
                return JS_EXCEPTION;
            }
        }
    } else {
        if (!to_real(ctx, argv[0], v.x) || !to_real(ctx, argv[1], v.y)) {
            return JS_EXCEPTION;
        }
    }
    return create_constructed_builtin(ctx, new_target, ids->builtin_vector2, v);
}

JSValue vec2_get_comp(::JSContext *ctx, JSValueConst this_val, int magic) {
    auto *op = get_vec2_this(ctx, this_val);
    if (!op) {
        return JS_EXCEPTION;
    }
    return JS_NewFloat64(ctx, static_cast<double>(magic == 0 ? op->value.x : op->value.y));
}

JSValue vec2_set_comp(::JSContext *ctx, JSValueConst this_val, JSValueConst val, int magic) {
    auto *op = get_vec2_this(ctx, this_val);
    if (!op) {
        return JS_EXCEPTION;
    }
    godot::real_t c = 0;
    if (!to_real(ctx, val, c)) {
        return JS_EXCEPTION;
    }
    if (magic == 0) {
        op->value.x = c;
    } else {
        op->value.y = c;
    }
    return JS_UNDEFINED;
}

JSValue vec2_add(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector2.add expects 1 argument");
    }
    auto *b = get_vec2_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value + b->value);
}

JSValue vec2_sub(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector2.sub expects 1 argument");
    }
    auto *b = get_vec2_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value - b->value);
}

JSValue vec2_mul(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector2.mul expects 1 argument");
    }
    if (auto *b = static_cast<BuiltinOpaque<godot::Vector2> *>(JS_GetOpaque(argv[0], cid))) {
        return wrap_builtin_raw(ctx, cid, a->value * b->value);
    }
    godot::real_t s = 0;
    if (!to_real(ctx, argv[0], s)) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value * s);
}

JSValue vec2_div(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector2.div expects 1 argument");
    }
    if (auto *b = static_cast<BuiltinOpaque<godot::Vector2> *>(JS_GetOpaque(argv[0], cid))) {
        return wrap_builtin_raw(ctx, cid, a->value / b->value);
    }
    godot::real_t s = 0;
    if (!to_real(ctx, argv[0], s)) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value / s);
}

JSValue vec2_negate(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, -a->value);
}

JSValue vec2_equals(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_FALSE;
    }
    auto *b = static_cast<BuiltinOpaque<godot::Vector2> *>(JS_GetOpaque(argv[0], cid));
    if (!b) {
        return JS_FALSE;
    }
    return JS_NewBool(ctx, a->value.is_equal_approx(b->value));
}

JSValue vec2_clone(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value);
}

JSValue vec2_length(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    auto *a = get_vec2_this(ctx, this_val);
    if (!a) {
        return JS_EXCEPTION;
    }
    return JS_NewFloat64(ctx, static_cast<double>(a->value.length()));
}

JSValue vec2_length_squared(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    auto *a = get_vec2_this(ctx, this_val);
    if (!a) {
        return JS_EXCEPTION;
    }
    return JS_NewFloat64(ctx, static_cast<double>(a->value.length_squared()));
}

JSValue vec2_normalized(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value.normalized());
}

JSValue vec2_dot(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector2.dot expects 1 argument");
    }
    auto *b = get_vec2_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return JS_NewFloat64(ctx, static_cast<double>(a->value.dot(b->value)));
}

JSValue vec2_distance_to(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector2.distance_to expects 1 argument");
    }
    auto *b = get_vec2_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return JS_NewFloat64(ctx, static_cast<double>(a->value.distance_to(b->value)));
}

JSValue vec2_lerp(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec2_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 2) {
        return JS_ThrowTypeError(ctx, "Vector2.lerp expects 2 arguments");
    }
    auto *b = get_vec2_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    godot::real_t w = 0;
    if (!to_real(ctx, argv[1], w)) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value.lerp(b->value, w));
}

JSValue vec2_to_string(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    auto *a = get_vec2_this(ctx, this_val);
    if (!a) {
        return JS_EXCEPTION;
    }
    godot::String s = godot::String("Vector2(") + godot::String::num(a->value.x) + ", " + godot::String::num(a->value.y) + ")";
    return godot_string_to_js(ctx, s);
}

const JSCFunctionListEntry kVector2ProtoFuncs[] = {
    JS_CGETSET_MAGIC_DEF("x", vec2_get_comp, vec2_set_comp, 0),
    JS_CGETSET_MAGIC_DEF("y", vec2_get_comp, vec2_set_comp, 1),
    JS_CFUNC_DEF("add", 1, vec2_add),
    JS_CFUNC_DEF("sub", 1, vec2_sub),
    JS_CFUNC_DEF("mul", 1, vec2_mul),
    JS_CFUNC_DEF("div", 1, vec2_div),
    JS_CFUNC_DEF("negate", 0, vec2_negate),
    JS_CFUNC_DEF("equals", 1, vec2_equals),
    JS_CFUNC_DEF("clone", 0, vec2_clone),
    JS_CFUNC_DEF("length", 0, vec2_length),
    JS_CFUNC_DEF("length_squared", 0, vec2_length_squared),
    JS_CFUNC_DEF("normalized", 0, vec2_normalized),
    JS_CFUNC_DEF("dot", 1, vec2_dot),
    JS_CFUNC_DEF("distance_to", 1, vec2_distance_to),
    JS_CFUNC_DEF("lerp", 2, vec2_lerp),
    JS_CFUNC_DEF("toString", 0, vec2_to_string),
};

// ============================================================================
// Vector3
// ============================================================================

BuiltinOpaque<godot::Vector3> *get_vec3_this(::JSContext *ctx, JSValueConst val, JSClassID *r_cid = nullptr) {
    const RuntimeClassIDs *ids = get_class_ids(ctx);
    if (!ids) {
        JS_ThrowInternalError(ctx, "Missing runtime class IDs");
        return nullptr;
    }
    if (r_cid) {
        *r_cid = ids->builtin_vector3;
    }
    return static_cast<BuiltinOpaque<godot::Vector3> *>(JS_GetOpaque2(ctx, val, ids->builtin_vector3));
}

BuiltinOpaque<godot::Vector3> *get_vec3_arg(::JSContext *ctx, JSValueConst val, JSClassID cid) {
    return static_cast<BuiltinOpaque<godot::Vector3> *>(JS_GetOpaque2(ctx, val, cid));
}

JSValue vec3_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const RuntimeClassIDs *ids = get_class_ids(ctx);
    if (!ids) {
        return JS_ThrowInternalError(ctx, "Missing runtime class IDs");
    }

    godot::Vector3 v;
    if (argc == 0) {
        // Default (0, 0, 0)
    } else if (argc == 1) {
        if (auto *other = static_cast<BuiltinOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], ids->builtin_vector3))) {
            v = other->value;
        } else if (!JS_IsUndefined(argv[0])) {
            if (!to_real(ctx, argv[0], v.x)) {
                return JS_EXCEPTION;
            }
        }
    } else if (argc == 2) {
        if (!to_real(ctx, argv[0], v.x) || !to_real(ctx, argv[1], v.y)) {
            return JS_EXCEPTION;
        }
    } else {
        if (!to_real(ctx, argv[0], v.x) || !to_real(ctx, argv[1], v.y) || !to_real(ctx, argv[2], v.z)) {
            return JS_EXCEPTION;
        }
    }
    return create_constructed_builtin(ctx, new_target, ids->builtin_vector3, v);
}

JSValue vec3_get_comp(::JSContext *ctx, JSValueConst this_val, int magic) {
    auto *op = get_vec3_this(ctx, this_val);
    if (!op) {
        return JS_EXCEPTION;
    }
    godot::real_t c = (magic == 0) ? op->value.x : (magic == 1 ? op->value.y : op->value.z);
    return JS_NewFloat64(ctx, static_cast<double>(c));
}

JSValue vec3_set_comp(::JSContext *ctx, JSValueConst this_val, JSValueConst val, int magic) {
    auto *op = get_vec3_this(ctx, this_val);
    if (!op) {
        return JS_EXCEPTION;
    }
    godot::real_t c = 0;
    if (!to_real(ctx, val, c)) {
        return JS_EXCEPTION;
    }
    if (magic == 0) {
        op->value.x = c;
    } else if (magic == 1) {
        op->value.y = c;
    } else {
        op->value.z = c;
    }
    return JS_UNDEFINED;
}

JSValue vec3_add(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector3.add expects 1 argument");
    }
    auto *b = get_vec3_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value + b->value);
}

JSValue vec3_sub(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector3.sub expects 1 argument");
    }
    auto *b = get_vec3_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value - b->value);
}

JSValue vec3_mul(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector3.mul expects 1 argument");
    }
    if (auto *b = static_cast<BuiltinOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], cid))) {
        return wrap_builtin_raw(ctx, cid, a->value * b->value);
    }
    godot::real_t s = 0;
    if (!to_real(ctx, argv[0], s)) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value * s);
}

JSValue vec3_div(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector3.div expects 1 argument");
    }
    if (auto *b = static_cast<BuiltinOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], cid))) {
        return wrap_builtin_raw(ctx, cid, a->value / b->value);
    }
    godot::real_t s = 0;
    if (!to_real(ctx, argv[0], s)) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value / s);
}

JSValue vec3_negate(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, -a->value);
}

JSValue vec3_equals(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_FALSE;
    }
    auto *b = static_cast<BuiltinOpaque<godot::Vector3> *>(JS_GetOpaque(argv[0], cid));
    if (!b) {
        return JS_FALSE;
    }
    return JS_NewBool(ctx, a->value.is_equal_approx(b->value));
}

JSValue vec3_clone(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value);
}

JSValue vec3_length(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    auto *a = get_vec3_this(ctx, this_val);
    if (!a) {
        return JS_EXCEPTION;
    }
    return JS_NewFloat64(ctx, static_cast<double>(a->value.length()));
}

JSValue vec3_length_squared(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    auto *a = get_vec3_this(ctx, this_val);
    if (!a) {
        return JS_EXCEPTION;
    }
    return JS_NewFloat64(ctx, static_cast<double>(a->value.length_squared()));
}

JSValue vec3_normalized(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value.normalized());
}

JSValue vec3_dot(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector3.dot expects 1 argument");
    }
    auto *b = get_vec3_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return JS_NewFloat64(ctx, static_cast<double>(a->value.dot(b->value)));
}

JSValue vec3_cross(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector3.cross expects 1 argument");
    }
    auto *b = get_vec3_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value.cross(b->value));
}

JSValue vec3_distance_to(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Vector3.distance_to expects 1 argument");
    }
    auto *b = get_vec3_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return JS_NewFloat64(ctx, static_cast<double>(a->value.distance_to(b->value)));
}

JSValue vec3_lerp(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_vec3_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 2) {
        return JS_ThrowTypeError(ctx, "Vector3.lerp expects 2 arguments");
    }
    auto *b = get_vec3_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    godot::real_t w = 0;
    if (!to_real(ctx, argv[1], w)) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value.lerp(b->value, w));
}

JSValue vec3_to_string(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    auto *a = get_vec3_this(ctx, this_val);
    if (!a) {
        return JS_EXCEPTION;
    }
    godot::String s = godot::String("Vector3(") +
                      godot::String::num(a->value.x) + ", " +
                      godot::String::num(a->value.y) + ", " +
                      godot::String::num(a->value.z) + ")";
    return godot_string_to_js(ctx, s);
}

const JSCFunctionListEntry kVector3ProtoFuncs[] = {
    JS_CGETSET_MAGIC_DEF("x", vec3_get_comp, vec3_set_comp, 0),
    JS_CGETSET_MAGIC_DEF("y", vec3_get_comp, vec3_set_comp, 1),
    JS_CGETSET_MAGIC_DEF("z", vec3_get_comp, vec3_set_comp, 2),
    JS_CFUNC_DEF("add", 1, vec3_add),
    JS_CFUNC_DEF("sub", 1, vec3_sub),
    JS_CFUNC_DEF("mul", 1, vec3_mul),
    JS_CFUNC_DEF("div", 1, vec3_div),
    JS_CFUNC_DEF("negate", 0, vec3_negate),
    JS_CFUNC_DEF("equals", 1, vec3_equals),
    JS_CFUNC_DEF("clone", 0, vec3_clone),
    JS_CFUNC_DEF("length", 0, vec3_length),
    JS_CFUNC_DEF("length_squared", 0, vec3_length_squared),
    JS_CFUNC_DEF("normalized", 0, vec3_normalized),
    JS_CFUNC_DEF("dot", 1, vec3_dot),
    JS_CFUNC_DEF("cross", 1, vec3_cross),
    JS_CFUNC_DEF("distance_to", 1, vec3_distance_to),
    JS_CFUNC_DEF("lerp", 2, vec3_lerp),
    JS_CFUNC_DEF("toString", 0, vec3_to_string),
};

// ============================================================================
// Color
// ============================================================================

BuiltinOpaque<godot::Color> *get_color_this(::JSContext *ctx, JSValueConst val, JSClassID *r_cid = nullptr) {
    const RuntimeClassIDs *ids = get_class_ids(ctx);
    if (!ids) {
        JS_ThrowInternalError(ctx, "Missing runtime class IDs");
        return nullptr;
    }
    if (r_cid) {
        *r_cid = ids->builtin_color;
    }
    return static_cast<BuiltinOpaque<godot::Color> *>(JS_GetOpaque2(ctx, val, ids->builtin_color));
}

BuiltinOpaque<godot::Color> *get_color_arg(::JSContext *ctx, JSValueConst val, JSClassID cid) {
    return static_cast<BuiltinOpaque<godot::Color> *>(JS_GetOpaque2(ctx, val, cid));
}

JSValue color_ctor(::JSContext *ctx, JSValueConst new_target, int argc, JSValueConst *argv) {
    const RuntimeClassIDs *ids = get_class_ids(ctx);
    if (!ids) {
        return JS_ThrowInternalError(ctx, "Missing runtime class IDs");
    }

    godot::Color c; // Default (0, 0, 0, 1)
    if (argc == 0) {
        // Default
    } else if (argc == 1) {
        if (auto *other = static_cast<BuiltinOpaque<godot::Color> *>(JS_GetOpaque(argv[0], ids->builtin_color))) {
            c = other->value;
        } else if (JS_IsString(argv[0])) {
            size_t len = 0;
            const char *cstr = JS_ToCStringLen(ctx, &len, argv[0]);
            if (!cstr) {
                return JS_EXCEPTION;
            }
            godot::String code = godot::String::utf8(cstr, static_cast<int64_t>(len));
            JS_FreeCString(ctx, cstr);
            c = godot::Color(code);
        } else if (!JS_IsUndefined(argv[0])) {
            if (!to_float(ctx, argv[0], c.r)) {
                return JS_EXCEPTION;
            }
        }
    } else if (argc == 2) {
        if (auto *other = static_cast<BuiltinOpaque<godot::Color> *>(JS_GetOpaque(argv[0], ids->builtin_color))) {
            float alpha = 1.0f;
            if (!to_float(ctx, argv[1], alpha)) {
                return JS_EXCEPTION;
            }
            c = godot::Color(other->value, alpha);
        } else {
            if (!to_float(ctx, argv[0], c.r) || !to_float(ctx, argv[1], c.g)) {
                return JS_EXCEPTION;
            }
        }
    } else if (argc == 3) {
        if (!to_float(ctx, argv[0], c.r) || !to_float(ctx, argv[1], c.g) || !to_float(ctx, argv[2], c.b)) {
            return JS_EXCEPTION;
        }
        c.a = 1.0f;
    } else {
        if (!to_float(ctx, argv[0], c.r) ||
            !to_float(ctx, argv[1], c.g) ||
            !to_float(ctx, argv[2], c.b) ||
            !to_float(ctx, argv[3], c.a)) {
            return JS_EXCEPTION;
        }
    }
    return create_constructed_builtin(ctx, new_target, ids->builtin_color, c);
}

JSValue color_get_comp(::JSContext *ctx, JSValueConst this_val, int magic) {
    auto *op = get_color_this(ctx, this_val);
    if (!op) {
        return JS_EXCEPTION;
    }
    float comp = 0.0f;
    switch (magic) {
        case 0: comp = op->value.r; break;
        case 1: comp = op->value.g; break;
        case 2: comp = op->value.b; break;
        default: comp = op->value.a; break;
    }
    return JS_NewFloat64(ctx, static_cast<double>(comp));
}

JSValue color_set_comp(::JSContext *ctx, JSValueConst this_val, JSValueConst val, int magic) {
    auto *op = get_color_this(ctx, this_val);
    if (!op) {
        return JS_EXCEPTION;
    }
    float comp = 0.0f;
    if (!to_float(ctx, val, comp)) {
        return JS_EXCEPTION;
    }
    switch (magic) {
        case 0: op->value.r = comp; break;
        case 1: op->value.g = comp; break;
        case 2: op->value.b = comp; break;
        default: op->value.a = comp; break;
    }
    return JS_UNDEFINED;
}

JSValue color_add(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_color_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Color.add expects 1 argument");
    }
    auto *b = get_color_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value + b->value);
}

JSValue color_sub(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_color_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Color.sub expects 1 argument");
    }
    auto *b = get_color_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value - b->value);
}

JSValue color_mul(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_color_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_ThrowTypeError(ctx, "Color.mul expects 1 argument");
    }
    if (auto *b = static_cast<BuiltinOpaque<godot::Color> *>(JS_GetOpaque(argv[0], cid))) {
        return wrap_builtin_raw(ctx, cid, a->value * b->value);
    }
    float s = 0.0f;
    if (!to_float(ctx, argv[0], s)) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value * s);
}

JSValue color_equals(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_color_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 1) {
        return JS_FALSE;
    }
    auto *b = static_cast<BuiltinOpaque<godot::Color> *>(JS_GetOpaque(argv[0], cid));
    if (!b) {
        return JS_FALSE;
    }
    return JS_NewBool(ctx, a->value.is_equal_approx(b->value));
}

JSValue color_clone(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    JSClassID cid = 0;
    auto *a = get_color_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value);
}

JSValue color_lerp(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    JSClassID cid = 0;
    auto *a = get_color_this(ctx, this_val, &cid);
    if (!a) {
        return JS_EXCEPTION;
    }
    if (argc < 2) {
        return JS_ThrowTypeError(ctx, "Color.lerp expects 2 arguments");
    }
    auto *b = get_color_arg(ctx, argv[0], cid);
    if (!b) {
        return JS_EXCEPTION;
    }
    float w = 0.0f;
    if (!to_float(ctx, argv[1], w)) {
        return JS_EXCEPTION;
    }
    return wrap_builtin_raw(ctx, cid, a->value.lerp(b->value, w));
}

JSValue color_to_html(::JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    auto *a = get_color_this(ctx, this_val);
    if (!a) {
        return JS_EXCEPTION;
    }
    bool with_alpha = true;
    if (argc >= 1 && !JS_IsUndefined(argv[0])) {
        int b = JS_ToBool(ctx, argv[0]);
        if (b < 0) {
            return JS_EXCEPTION;
        }
        with_alpha = (b != 0);
    }
    return godot_string_to_js(ctx, a->value.to_html(with_alpha));
}

JSValue color_to_string(::JSContext *ctx, JSValueConst this_val, int /*argc*/, JSValueConst * /*argv*/) {
    auto *a = get_color_this(ctx, this_val);
    if (!a) {
        return JS_EXCEPTION;
    }
    godot::String s = godot::String("Color(") +
                      godot::String::num(a->value.r) + ", " +
                      godot::String::num(a->value.g) + ", " +
                      godot::String::num(a->value.b) + ", " +
                      godot::String::num(a->value.a) + ")";
    return godot_string_to_js(ctx, s);
}

const JSCFunctionListEntry kColorProtoFuncs[] = {
    JS_CGETSET_MAGIC_DEF("r", color_get_comp, color_set_comp, 0),
    JS_CGETSET_MAGIC_DEF("g", color_get_comp, color_set_comp, 1),
    JS_CGETSET_MAGIC_DEF("b", color_get_comp, color_set_comp, 2),
    JS_CGETSET_MAGIC_DEF("a", color_get_comp, color_set_comp, 3),
    JS_CFUNC_DEF("add", 1, color_add),
    JS_CFUNC_DEF("sub", 1, color_sub),
    JS_CFUNC_DEF("mul", 1, color_mul),
    JS_CFUNC_DEF("equals", 1, color_equals),
    JS_CFUNC_DEF("clone", 0, color_clone),
    JS_CFUNC_DEF("lerp", 2, color_lerp),
    JS_CFUNC_DEF("to_html", 1, color_to_html),
    JS_CFUNC_DEF("toString", 0, color_to_string),
};

// ============================================================================
// Installation helpers
// ============================================================================

const JSClassDef kVector2ClassDef = {
    "Vector2",
    &builtin_finalizer,
    nullptr,
    nullptr,
    nullptr,
};

const JSClassDef kVector3ClassDef = {
    "Vector3",
    &builtin_finalizer,
    nullptr,
    nullptr,
    nullptr,
};

const JSClassDef kColorClassDef = {
    "Color",
    &builtin_finalizer,
    nullptr,
    nullptr,
    nullptr,
};

bool install_class_on_context(
    ::JSContext *raw_ctx,
    JSClassID class_id,
    const char *name,
    JSCFunction *ctor_fn,
    int ctor_length,
    const JSCFunctionListEntry *proto_funcs,
    int proto_funcs_len) {
    JSValue proto = JS_NewObject(raw_ctx);
    if (JS_IsException(proto)) {
        return false;
    }
    if (JS_SetPropertyFunctionList(raw_ctx, proto, proto_funcs, proto_funcs_len) < 0) {
        JS_FreeValue(raw_ctx, proto);
        return false;
    }

    JSValue ctor = JS_NewCFunction2(raw_ctx, ctor_fn, name, ctor_length, JS_CFUNC_constructor, 0);
    if (JS_IsException(ctor)) {
        JS_FreeValue(raw_ctx, proto);
        return false;
    }

    JS_SetConstructor(raw_ctx, ctor, proto);
    // JS_SetClassProto takes ownership of proto.
    JS_SetClassProto(raw_ctx, class_id, proto);

    JSValue global = JS_GetGlobalObject(raw_ctx);
    // JS_SetPropertyStr takes ownership of ctor.
    int res = JS_SetPropertyStr(raw_ctx, global, name, ctor);
    JS_FreeValue(raw_ctx, global);
    return res >= 0;
}

void ensure_proto_installed(JSContextImpl *ctx_impl, JSClassID class_id, const char *type_name) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    JSValue proto = JS_GetClassProto(raw_ctx, class_id);
    bool missing = JS_IsNull(proto) || JS_IsUndefined(proto);
    JS_FreeValue(raw_ctx, proto);
    if (missing) {
        install_builtin_type(ctx_impl, godot::String(type_name));
    }
}

} // namespace

void register_classes_on_runtime(::JSRuntime *raw_rt, const RuntimeClassIDs &ids) {
    if (!raw_rt) {
        return;
    }
    if (ids.builtin_vector2 != JS_INVALID_CLASS_ID && !JS_IsRegisteredClass(raw_rt, ids.builtin_vector2)) {
        JS_NewClass(raw_rt, ids.builtin_vector2, &kVector2ClassDef);
    }
    if (ids.builtin_vector3 != JS_INVALID_CLASS_ID && !JS_IsRegisteredClass(raw_rt, ids.builtin_vector3)) {
        JS_NewClass(raw_rt, ids.builtin_vector3, &kVector3ClassDef);
    }
    if (ids.builtin_color != JS_INVALID_CLASS_ID && !JS_IsRegisteredClass(raw_rt, ids.builtin_color)) {
        JS_NewClass(raw_rt, ids.builtin_color, &kColorClassDef);
    }
    detail::register_extended_classes_on_runtime(raw_rt, ids);
}

bool install_builtin_type(JSContextImpl *ctx_impl, const godot::String &type_name) {
    if (!ctx_impl || ctx_impl->is_disposed() || !ctx_impl->runtime_impl()) {
        return false;
    }
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    const RuntimeClassIDs &ids = ctx_impl->runtime_impl()->class_ids();

    // Ensure classes are registered on the runtime before setting prototypes.
    register_classes_on_runtime(ctx_impl->runtime_impl()->raw_runtime(), ids);

    if (type_name == "Vector2") {
        return install_class_on_context(
            raw_ctx,
            ids.builtin_vector2,
            "Vector2",
            &vec2_ctor,
            2,
            kVector2ProtoFuncs,
            static_cast<int>(std::size(kVector2ProtoFuncs)));
    }
    if (type_name == "Vector3") {
        return install_class_on_context(
            raw_ctx,
            ids.builtin_vector3,
            "Vector3",
            &vec3_ctor,
            3,
            kVector3ProtoFuncs,
            static_cast<int>(std::size(kVector3ProtoFuncs)));
    }
    if (type_name == "Color") {
        return install_class_on_context(
            raw_ctx,
            ids.builtin_color,
            "Color",
            &color_ctor,
            4,
            kColorProtoFuncs,
            static_cast<int>(std::size(kColorProtoFuncs)));
    }
    return detail::install_extended_builtin_type(ctx_impl, type_name);
}

void install_all_builtin_types(JSContextImpl *ctx_impl) {
    install_builtin_type(ctx_impl, "Vector2");
    install_builtin_type(ctx_impl, "Vector3");
    install_builtin_type(ctx_impl, "Color");
    detail::install_all_extended_builtin_types(ctx_impl);
}

JSValue wrap_vector2(JSContextImpl *ctx_impl, const godot::Vector2 &v) {
    if (!ctx_impl || ctx_impl->is_disposed() || !ctx_impl->runtime_impl()) {
        return JS_UNDEFINED;
    }
    const RuntimeClassIDs &ids = ctx_impl->runtime_impl()->class_ids();
    register_classes_on_runtime(ctx_impl->runtime_impl()->raw_runtime(), ids);
    ensure_proto_installed(ctx_impl, ids.builtin_vector2, "Vector2");
    return wrap_builtin_raw(ctx_impl->raw_context(), ids.builtin_vector2, v);
}

JSValue wrap_vector3(JSContextImpl *ctx_impl, const godot::Vector3 &v) {
    if (!ctx_impl || ctx_impl->is_disposed() || !ctx_impl->runtime_impl()) {
        return JS_UNDEFINED;
    }
    const RuntimeClassIDs &ids = ctx_impl->runtime_impl()->class_ids();
    register_classes_on_runtime(ctx_impl->runtime_impl()->raw_runtime(), ids);
    ensure_proto_installed(ctx_impl, ids.builtin_vector3, "Vector3");
    return wrap_builtin_raw(ctx_impl->raw_context(), ids.builtin_vector3, v);
}

JSValue wrap_color(JSContextImpl *ctx_impl, const godot::Color &c) {
    if (!ctx_impl || ctx_impl->is_disposed() || !ctx_impl->runtime_impl()) {
        return JS_UNDEFINED;
    }
    const RuntimeClassIDs &ids = ctx_impl->runtime_impl()->class_ids();
    register_classes_on_runtime(ctx_impl->runtime_impl()->raw_runtime(), ids);
    ensure_proto_installed(ctx_impl, ids.builtin_color, "Color");
    return wrap_builtin_raw(ctx_impl->raw_context(), ids.builtin_color, c);
}

bool try_unwrap_builtin(JSContextImpl *ctx_impl, JSValueConst val, godot::Variant &r_out) {
    if (!ctx_impl || ctx_impl->is_disposed() || !ctx_impl->runtime_impl() || !JS_IsObject(val)) {
        return false;
    }
    const RuntimeClassIDs &ids = ctx_impl->runtime_impl()->class_ids();
    JSClassID cid = JS_GetClassID(val);
    if (cid == JS_INVALID_CLASS_ID) {
        return false;
    }

    if (cid == ids.builtin_vector2) {
        if (auto *op = static_cast<BuiltinOpaque<godot::Vector2> *>(JS_GetOpaque(val, cid))) {
            r_out = op->value;
            return true;
        }
        return false;
    }
    if (cid == ids.builtin_vector3) {
        if (auto *op = static_cast<BuiltinOpaque<godot::Vector3> *>(JS_GetOpaque(val, cid))) {
            r_out = op->value;
            return true;
        }
        return false;
    }
    if (cid == ids.builtin_color) {
        if (auto *op = static_cast<BuiltinOpaque<godot::Color> *>(JS_GetOpaque(val, cid))) {
            r_out = op->value;
            return true;
        }
        return false;
    }
    return detail::try_unwrap_extended_builtin(ctx_impl, val, r_out);
}

} // namespace gdjs::builtins
