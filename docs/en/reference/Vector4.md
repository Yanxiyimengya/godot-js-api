# Vector4

A 4D floating-point vector.

## Description

Create instances in JavaScript via `new Vector4(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Vector4"]))` or `ctx.register_all_builtin_types()`.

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
| [`new Vector4()`](#constructor-1) |
| [`new Vector4(v: Vector4)`](#constructor-2) |
| [`new Vector4(s: number)`](#constructor-3) |
| [`new Vector4(x: number, y: number, z: number, w: number)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `Vector4` | [`add(rhs: Vector4)`](#add) |
| `Vector4` | [`sub(rhs: Vector4)`](#sub) |
| `number` | [`dot(rhs: Vector4)`](#dot) |
| `Vector4` | [`normalized()`](#normalized) |
| `number` | [`length()`](#length) |
| `Vector4` | [`lerp(to: Vector4, weight: number)`](#lerp) |
| `boolean` | [`equals(rhs: Vector4)`](#equals) |
| `Vector4` | [`clone()`](#clone) |

## Property Descriptions

### x

`x: number`

The x component.

### y

`y: number`

The y component.

### z

`z: number`

The z component.

### w

`w: number`

The w component.

## Constructor Descriptions

### Constructor 1

`new Vector4()`

Creates an instance with Godot's default value.

### Constructor 2

`new Vector4(v: Vector4)`

Copies the given Vector4.

### Constructor 3

`new Vector4(s: number)`

Sets every component to `s`.

### Constructor 4

`new Vector4(x: number, y: number, z: number, w: number)`

Constructs an instance from `x`, `y`, `z`, and `w`.

## Method Descriptions

### add

`add(rhs: Vector4): Vector4`

Adds the argument and returns a new value.

### sub

`sub(rhs: Vector4): Vector4`

Subtracts the argument and returns a new value.

### dot

`dot(rhs: Vector4): number`

Returns the dot product of the two vectors.

### normalized

`normalized(): Vector4`

Returns a normalized copy.

### length

`length(): number`

Returns the Euclidean length.

### lerp

`lerp(to: Vector4, weight: number): Vector4`

Linearly interpolates from the current value to `to` by `weight`. `0` corresponds to the current value and `1` to the target value.

### equals

`equals(rhs: Vector4): boolean`

Compares whether all components are equal.

### clone

`clone(): Vector4`

Returns an independent copy of the current value.
