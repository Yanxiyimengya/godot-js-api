#pragma once

#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <quickjs.h>

namespace gdjs {
class JSContextImpl;

// Borrowed for the duration of a synchronous call.
struct Arguments {
    Arguments(const godot::Variant *const *values, int n) : pointers(values), count(n) {}
    explicit Arguments(const godot::Array &values) : array(&values), count(static_cast<int>(values.size())) {}

    const godot::Variant *const *pointers = nullptr;
    const godot::Array *array = nullptr;
    int count;
};

enum class CallKind { Function, Constructor };

// Callers validate the thread and handle first. The scope covers receiver lookup,
// argument conversion and result conversion, including reentrant getters.
godot::Variant invoke_js(JSContextImpl &context, JSValueConst fn, Arguments args,
                         CallKind kind = CallKind::Function, const godot::Variant *receiver = nullptr);
godot::Variant invoke_method(JSContextImpl &context, JSValueConst object,
                             const godot::StringName &method, Arguments args);
} // namespace gdjs
