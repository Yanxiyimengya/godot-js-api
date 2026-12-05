# Quaternion

A quaternion representing a 3D rotation.

## Description

Create instances in JavaScript via `new Quaternion(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Quaternion"]))` or `ctx.register_all_builtin_types()`.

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
| [`new Quaternion()`](#constructor-1) |
| [`new Quaternion(q: Quaternion)`](#constructor-2) |
| [`new Quaternion(basis: Basis)`](#constructor-3) |
| [`new Quaternion(axis: Vector3, angle: number)`](#constructor-4) |
| [`new Quaternion(x: number, y: number, z: number, w: number)`](#constructor-5) |

## Methods

| Return Type | Method |
| --- | --- |
| `Quaternion` | [`mul(rhs: Quaternion)`](#mul) |
| `Vector3` | [`mul(rhs: Vector3)`](#mul-vector3) |
| `Quaternion` | [`inverse()`](#inverse) |
| `Quaternion` | [`normalized()`](#normalized) |
| `Quaternion` | [`slerp(to: Quaternion, weight: number)`](#slerp) |
| `Vector3` | [`get_euler()`](#get-euler) |
| `boolean` | [`equals(other: Quaternion)`](#equals) |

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

`new Quaternion()`

Creates the identity value.

### Constructor 2

`new Quaternion(q: Quaternion)`

Copies the given Quaternion.

### Constructor 3

`new Quaternion(basis: Basis)`

Extracts the rotation from a basis matrix.

### Constructor 4

`new Quaternion(axis: Vector3, angle: number)`

Constructs from a rotation axis and an angle in radians.

### Constructor 5

`new Quaternion(x: number, y: number, z: number, w: number)`

Constructs an instance from `x`, `y`, `z`, and `w`.

## Method Descriptions

### mul

`mul(rhs: Quaternion): Quaternion`

Composes two rotations.

### mul (Vector3)

`mul(rhs: Vector3): Vector3`

Rotates the vector by the current quaternion and returns the rotated vector.

### inverse

`inverse(): Quaternion`

Returns the inverse of the current value.

### normalized

`normalized(): Quaternion`

Returns a normalized copy.

### slerp

`slerp(to: Quaternion, weight: number): Quaternion`

Performs spherical linear interpolation toward the target quaternion's rotation by `weight`.

### get_euler

`get_euler(): Vector3`

Returns the Euler angles in radians.

### equals

`equals(other: Quaternion): boolean`

Compares whether all components are equal.
