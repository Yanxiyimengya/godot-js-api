#pragma once

#include <godot_cpp/variant/variant.hpp>
#include <quickjs.h>

namespace gdjs::packed {
JSValue encode(::JSContext *ctx, const godot::Variant &value);
godot::Variant decode(::JSContext *ctx, JSValueConst value, int array_type);
} // namespace gdjs::packed
