# Vector4i

A 4D integer vector.

## Description

Create instances in JavaScript via `new Vector4i(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Vector4i"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `number` | [`x`](#x) |
| `number` | [`y`](#y) |
| `number` | [`z`](#z) |
| `number` | [`w`](#w) |

## Constructors

| Signature |
| --- |
| [`new Vector4i()`](#constructor-1) |
| [`new Vector4i(v: Vector4i)`](#constructor-2) |
| [`new Vector4i(s: number)`](#constructor-3) |
| [`new Vector4i(x: number, y: number, z: number, w: number)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `Vector4i` | [`add(rhs: Vector4i)`](#add) |
| `boolean` | [`equals(rhs: Vector4i)`](#equals) |

## Property Descriptions

### x

`x: number`

The x component. Uses an integer value.

### y

`y: number`

The y component. Uses an integer value.

### z

`z: number`

The z component. Uses an integer value.

### w

`w: number`

The w component. Uses an integer value.

## Constructor Descriptions

### Constructor 1

`new Vector4i()`

Creates an instance with Godot's default value.

### Constructor 2

`new Vector4i(v: Vector4i)`

Copies the given Vector4i.

### Constructor 3

`new Vector4i(s: number)`

Sets every component to `s`.

### Constructor 4

`new Vector4i(x: number, y: number, z: number, w: number)`

Constructs an instance from `x`, `y`, `z`, and `w`.

## Method Descriptions

### add

`add(rhs: Vector4i): Vector4i`

Adds the argument and returns a new value.

### equals

`equals(rhs: Vector4i): boolean`

Compares whether all components are equal.
