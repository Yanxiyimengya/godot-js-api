# Basis

A basis matrix for 3D transformations.

## Description

Create instances in JavaScript via `new Basis(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Basis"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `Vector3` | [`x`](#x) |
| `Vector3` | [`y`](#y) |
| `Vector3` | [`z`](#z) |

## Constructors

| Signature |
| --- |
| [`new Basis()`](#constructor-1) |
| [`new Basis(b: Basis)`](#constructor-2) |
| [`new Basis(q: Quaternion)`](#constructor-3) |
| [`new Basis(axis: Vector3, angle: number)`](#constructor-4) |
| [`new Basis(x: Vector3, y: Vector3, z: Vector3)`](#constructor-5) |

## Methods

| Return Type | Method |
| --- | --- |
| `Basis` | [`inverse()`](#inverse) |
| `Basis` | [`transposed()`](#transposed) |
| `number` | [`determinant()`](#determinant) |
| `Vector3` | [`get_scale()`](#get-scale) |
| `Vector3` | [`xform(v: Vector3)`](#xform) |

## Property Descriptions

### x

`x: Vector3`

The basis vector for the X axis.

### y

`y: Vector3`

The basis vector for the Y axis.

### z

`z: Vector3`

The basis vector for the Z axis.

## Constructor Descriptions

### Constructor 1

`new Basis()`

Creates the identity value.

### Constructor 2

`new Basis(b: Basis)`

Copies the given Basis.

### Constructor 3

`new Basis(q: Quaternion)`

Constructs a basis matrix from a quaternion's rotation.

### Constructor 4

`new Basis(axis: Vector3, angle: number)`

Constructs from a rotation axis and an angle in radians.

### Constructor 5

`new Basis(x: Vector3, y: Vector3, z: Vector3)`

Constructs an instance from `x`, `y`, and `z`.

## Method Descriptions

### inverse

`inverse(): Basis`

Returns the inverse of the current value.

### transposed

`transposed(): Basis`

Returns the transpose of the basis matrix.

### determinant

`determinant(): number`

Returns the determinant of the basis matrix.

### get_scale

`get_scale(): Vector3`

Returns the scale along each axis of the basis matrix.

### xform

`xform(v: Vector3): Vector3`

Transforms the vector by the current basis matrix or transform and returns the result.
