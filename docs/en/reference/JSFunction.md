# JSFunction

Inherits: `RefCounted`

Godot-side proxy for a JavaScript function.

## Description

A function proxy is bound to the context that created it. From GDScript, you can invoke the function, construct objects, or convert it to a Godot `Callable`.

## Methods

| Return Type | Method |
| --- | --- |
| `bool` | [`is_valid()`](#method-0) |
| `JSContext` | [`get_context()`](#method-1) |
| `Variant` | [`invoke(...args)`](#method-2) |
| `Variant` | [`invokev(args: Array)`](#method-3) |
| `Variant` | [`call_with_this(this_arg: Variant, args: Array = [])`](#method-4) |
| `Variant` | [`construct(args: Array = [])`](#method-5) |
| `Callable` | [`to_callable()`](#method-6) |

## Method Descriptions

### is_valid {#method-0}

`is_valid() → bool`

Checks whether the function proxy and its owning context are valid.

### get_context {#method-1}

`get_context() → JSContext`

Returns the owning context.

### invoke {#method-2}

`invoke(...args) → Variant`

Calls the function with variadic arguments.

### invokev {#method-3}

`invokev(args: Array) → Variant`

Calls the function using an array of arguments.

### call_with_this {#method-4}

`call_with_this(this_arg: Variant, args: Array = []) → Variant`

Calls the function with JS `this` explicitly bound to `this_arg`.

### construct {#method-5}

`construct(args: Array = []) → Variant`

Invokes a constructible function with `new` semantics.

### to_callable {#method-6}

`to_callable() → Callable`

Creates a `Callable` that can be connected to Godot signals. Use `CONNECT_DEFERRED` for cross-thread signals.

## Example

```gdscript
var fn = ctx.eval("(a, b) => a + b")
if fn is JSFunction:
    print(fn.invoke(20, 22))
```
