#pragma once

#include <memory>

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <quickjs.h>

namespace gdjs {

class JSContextImpl;
struct RuntimeClassIDs;

// Registers the Godot Object Wrapper JSClassDef (with finalizer + Proxy/member dispatch) on runtime.
void register_object_wrapper_class_on_runtime(::JSRuntime *raw_rt, const RuntimeClassIDs &ids);

// Wraps a Godot Object safely (ObjectID validation + RefCounted strong ref).
// Preserves identity (a === a) within the same JSContext via weak-view cache.
JSValue wrap_godot_object(JSContextImpl *ctx_impl, godot::Object *obj, JSValueConst custom_proto = JS_UNDEFINED);

// Attempts to unwrap a Godot Object from a JSValue. Returns true if val is a GodotObjectWrapper.
// Sets *r_obj to nullptr if the underlying Godot object was already freed.
bool try_unwrap_godot_object(JSContextImpl *ctx_impl, JSValueConst val, godot::Object **r_obj);

} // namespace gdjs
