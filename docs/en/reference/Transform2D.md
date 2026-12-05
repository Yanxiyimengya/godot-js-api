# Transform2D

A 2D affine transformation.

## Description

Create instances in JavaScript via `new Transform2D(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Transform2D"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `Vector2` | [`x`](#x) |
| `Vector2` | [`y`](#y) |
| `Vector2` | [`origin`](#origin) |

## Constructors

| Signature |
| --- |
| [`new Transform2D()`](#constructor-1) |
| [`new Transform2D(t: Transform2D)`](#constructor-2) |
| [`new Transform2D(rotation: number, position: Vector2)`](#constructor-3) |
| [`new Transform2D(x: Vector2, y: Vector2, origin: Vector2)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `Transform2D` | [`translated(offset: Vector2)`](#translated) |
| `Transform2D` | [`rotated(angle: number)`](#rotated) |
| `Vector2` | [`xform(v: Vector2)`](#xform) |
| `number` | [`get_rotation()`](#get-rotation) |
| `Transform2D` | [`affine_inverse()`](#affine-inverse) |

## Property Descriptions

### x

`x: Vector2`

The basis vector for the X axis.

### y

`y: Vector2`

The basis vector for the Y axis.

### origin

`origin: Vector2`

The translation component of the transform.

## Constructor Descriptions

### Constructor 1

`new Transform2D()`

Creates the identity value.

### Constructor 2

`new Transform2D(t: Transform2D)`

Copies the given Transform2D.

### Constructor 3

`new Transform2D(rotation: number, position: Vector2)`

Constructs an instance from `rotation` and `position`.

### Constructor 4

`new Transform2D(x: Vector2, y: Vector2, origin: Vector2)`

Constructs an instance from `x`, `y`, and `origin`.

## Method Descriptions

### translated

`translated(offset: Vector2): Transform2D`

Returns the transform with the translation applied.

### rotated

`rotated(angle: number): Transform2D`

Returns the transform rotated around the origin by the specified angle in radians.

### xform

`xform(v: Vector2): Vector2`

Transforms the vector by the current basis matrix or transform and returns the result.

### get_rotation

`get_rotation(): number`

Returns the rotation of the 2D transform in radians.

### affine_inverse

`affine_inverse(): Transform2D`

Returns the affine inverse transform, supporting scale.
