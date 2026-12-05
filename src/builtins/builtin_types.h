#pragma once

#include <godot_cpp/variant/aabb.hpp>
#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/plane.hpp>
#include <godot_cpp/variant/quaternion.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/rect2i.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <godot_cpp/variant/vector4.hpp>
#include <godot_cpp/variant/vector4i.hpp>

#include <quickjs.h>

#include "core/js_context.h"
#include "core/js_runtime.h"

namespace gdjs::builtins {

// Registers JSClassDef with js_free_rt finalizers for all 15 supported builtin math types.
void register_classes_on_runtime(::JSRuntime *raw_rt, const RuntimeClassIDs &ids);

// Installs a single builtin type by name on globalThis and sets its class prototype.
bool install_builtin_type(JSContextImpl *ctx_impl, const godot::String &type_name);

// Installs all 15 supported builtin math types on the context.
void install_all_builtin_types(JSContextImpl *ctx_impl);

// Wrappers for all 15 builtin math types.
JSValue wrap_vector2(JSContextImpl *ctx_impl, const godot::Vector2 &v);
JSValue wrap_vector2i(JSContextImpl *ctx_impl, const godot::Vector2i &v);
JSValue wrap_vector3(JSContextImpl *ctx_impl, const godot::Vector3 &v);
JSValue wrap_vector3i(JSContextImpl *ctx_impl, const godot::Vector3i &v);
JSValue wrap_vector4(JSContextImpl *ctx_impl, const godot::Vector4 &v);
JSValue wrap_vector4i(JSContextImpl *ctx_impl, const godot::Vector4i &v);
JSValue wrap_color(JSContextImpl *ctx_impl, const godot::Color &c);
JSValue wrap_rect2(JSContextImpl *ctx_impl, const godot::Rect2 &r);
JSValue wrap_rect2i(JSContextImpl *ctx_impl, const godot::Rect2i &r);
JSValue wrap_quaternion(JSContextImpl *ctx_impl, const godot::Quaternion &q);
JSValue wrap_basis(JSContextImpl *ctx_impl, const godot::Basis &b);
JSValue wrap_transform2d(JSContextImpl *ctx_impl, const godot::Transform2D &t);
JSValue wrap_transform3d(JSContextImpl *ctx_impl, const godot::Transform3D &t);
JSValue wrap_plane(JSContextImpl *ctx_impl, const godot::Plane &p);
JSValue wrap_aabb(JSContextImpl *ctx_impl, const godot::AABB &a);

// Unwraps any of the 15 QuickJS builtin math instances into a Godot Variant.
bool try_unwrap_builtin(JSContextImpl *ctx_impl, JSValueConst val, godot::Variant &r_out);

// Internal extension hooks implemented in builtin_types_ext.cpp.
namespace detail {
void register_extended_classes_on_runtime(::JSRuntime *raw_rt, const RuntimeClassIDs &ids);
bool install_extended_builtin_type(JSContextImpl *ctx_impl, const godot::String &type_name);
void install_all_extended_builtin_types(JSContextImpl *ctx_impl);
bool try_unwrap_extended_builtin(JSContextImpl *ctx_impl, JSValueConst val, godot::Variant &r_out);
} // namespace detail

} // namespace gdjs::builtins
