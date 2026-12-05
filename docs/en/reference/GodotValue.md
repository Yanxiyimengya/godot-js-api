# GodotValue

Proxy that preserves native Godot value types in JavaScript.

## Description

Used to bridge `RID`, `Signal`, `Projection`, and Packed arrays. JS signal callbacks connected through this proxy are disconnected when the context is disposed.

## Methods

| Return Type | Method |
| --- | --- |
| `string` | [`get_type_name()`](#method-0) |
| `any` | [`call(method, ...args)`](#method-1) |
| `any` | [`get(member)`](#method-2) |
| `void` | [`set(member, value)`](#method-3) |
| `any` | [`get_at(index)`](#method-4) |
| `void` | [`set_at(index, value)`](#method-5) |

## Method Descriptions

### get_type_name {#method-0}

`get_type_name() → string`

Returns the Godot type name.

### call {#method-1}

`call(method, ...args) → any`

Calls a method on the native value. Invalid method names or arguments throw a JS exception.

### get {#method-2}

`get(member) → any`

Reads a named member from the native value.

### set {#method-3}

`set(member, value)`

Writes a converted value to a named member of the native value.

### get_at {#method-4}

`get_at(index) → any`

Reads an element from an indexable native value. Out-of-bounds access throws an exception.

### set_at {#method-5}

`set_at(index, value)`

Writes an element to an indexable native value. Packed array proxies modify their own copy.
