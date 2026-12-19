#pragma once

#include <memory>

#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/callable_custom.hpp>

#include <quickjs.h>

#include "core/handle_registry.h"

namespace gdjs {

class JSContextImpl;

// Wraps a Godot Callable as a callable JS function object.
JSValue wrap_godot_callable(JSContextImpl *ctx_impl, const godot::Callable &callable);

// Wraps a JS Function as a first-class Godot Callable (supports Signal.connect / disconnect).
godot::Callable make_js_callable(const std::shared_ptr<JSContextImpl> &ctx_impl, JSValueConst fn_val);

} // namespace gdjs
