# JSClassBuilder

Inherits: `RefCounted`

Defines a host class that can be instantiated from JavaScript.

## Description

Created via `JSContext.define_class()`. The constructor callback returns an instance state, which is passed to instance method and property callbacks. Each builder can build one class.

## Methods

| Return Type | Method |
| --- | --- |
| `JSClassBuilder` | [`set_constructor(ctor: Callable)`](#method-0) |
| `JSClassBuilder` | [`add_method(name: StringName, callback: Callable)`](#method-1) |
| `JSClassBuilder` | [`add_property(name: StringName, getter: Callable, setter: Callable = Callable())`](#method-2) |
| `JSClassBuilder` | [`add_static_method(name: StringName, callback: Callable)`](#method-3) |
| `JSClassBuilder` | [`add_constant(name: StringName, value: Variant)`](#method-4) |
| `Variant` | [`build()`](#method-5) |

## Method Descriptions

### set_constructor {#method-0}

`set_constructor(ctor: Callable) → JSClassBuilder`

Sets the constructor callback. The callback receives `args: Array` and returns the instance state.

### add_method {#method-1}

`add_method(name: StringName, callback: Callable) → JSClassBuilder`

Registers an instance method. The callback receives the instance state and an arguments array.

### add_property {#method-2}

`add_property(name: StringName, getter: Callable, setter: Callable = Callable()) → JSClassBuilder`

Registers a property. The getter receives the instance state; the setter additionally receives the new value. Omit `setter` to define a read-only property.

### add_static_method {#method-3}

`add_static_method(name: StringName, callback: Callable) → JSClassBuilder`

Registers a static method on the constructor. The callback receives an arguments array.

### add_constant {#method-4}

`add_constant(name: StringName, value: Variant) → JSClassBuilder`

Registers a constant on the constructor; the value is converted according to bridging rules.

### build {#method-5}

`build() → Variant`

Builds and returns the `JSFunction` constructor. Returns a `JSError` on failure.

## Example

```gdscript
var builder := ctx.define_class("Counter")
builder.set_constructor(func(args): return {"value": int(args[0])})
builder.add_property("value", func(state): return state["value"])
var ctor = builder.build()
if ctor is JSFunction:
    print(ctx.eval("new Counter(42).value"))
```
