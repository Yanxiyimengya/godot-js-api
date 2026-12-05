# JSObject

Inherits: `RefCounted`

Godot-side proxy for a JavaScript object.

## Description

Class instances and module namespaces can be returned as proxies. In statically typed GDScript, use the property and method proxy APIs to access JS members.

## Methods

| Return Type | Method |
| --- | --- |
| `bool` | [`is_valid()`](#method-0) |
| `JSContext` | [`get_context()`](#method-1) |
| `Variant` | [`get_property(name: StringName)`](#method-2) |
| `bool` | [`set_property(name: StringName, value: Variant)`](#method-3) |
| `bool` | [`has_property(name: StringName)`](#method-4) |
| `bool` | [`delete_property(name: StringName)`](#method-5) |
| `PackedStringArray` | [`get_own_property_names()`](#method-6) |
| `Variant` | [`call_method(method_name: StringName, args: Array = [])`](#method-7) |
| `bool` | [`is_array()`](#method-8) |
| `bool` | [`instanceof_class(constructor: JSFunction)`](#method-9) |
| `Dictionary` | [`to_dictionary(max_depth: int = 8)`](#method-10) |
| `Array` | [`to_array(max_depth: int = 8)`](#method-11) |

## Method Descriptions

### is_valid {#method-0}

`is_valid() → bool`

Checks whether the object proxy and its owning context are valid.

### get_context {#method-1}

`get_context() → JSContext`

Returns the owning context.

### get_property {#method-2}

`get_property(name: StringName) → Variant`

Gets a property using JS property read semantics, including getters.

### set_property {#method-3}

`set_property(name: StringName, value: Variant) → bool`

Writes a converted property value, returning whether the write succeeded.

### has_property {#method-4}

`has_property(name: StringName) → bool`

Checks whether the object or its prototype chain provides the specified property.

### delete_property {#method-5}

`delete_property(name: StringName) → bool`

Deletes the specified property from the object.

### get_own_property_names {#method-6}

`get_own_property_names() → PackedStringArray`

Lists the object's own property names.

### call_method {#method-7}

`call_method(method_name: StringName, args: Array = []) → Variant`

Calls the specified method with JS `this` bound to the object itself.

### is_array {#method-8}

`is_array() → bool`

Checks whether the proxied JS object is an array.

### instanceof_class {#method-9}

`instanceof_class(constructor: JSFunction) → bool`

Evaluates the JS `instanceof` relationship against the specified constructor.

### to_dictionary {#method-10}

`to_dictionary(max_depth: int = 8) → Dictionary`

Copies properties into a dictionary. Maximum depth is 32; returns an empty dictionary and reports an error on failure.

### to_array {#method-11}

`to_array(max_depth: int = 8) → Array`

Copies a JS array. Maximum depth is 32; returns an empty array and reports an error on failure.

## Example

```gdscript
var obj = ctx.eval("new (class { get score() { return 42; } })()")
if obj is JSObject:
    print(obj.get_property("score"))
```
