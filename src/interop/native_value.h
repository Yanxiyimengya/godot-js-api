#pragma once

#include <godot_cpp/variant/variant.hpp>
#include <quickjs.h>

namespace gdjs {

class JSContextImpl;

void register_native_value_class(::JSRuntime *runtime, JSClassID class_id);
JSValue wrap_native_value(JSContextImpl *context, const godot::Variant &value);
bool try_unwrap_native_value(JSContextImpl *context, JSValueConst value, godot::Variant &out);

} // namespace gdjs
