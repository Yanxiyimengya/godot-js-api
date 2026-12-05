# Vector3

A 3D floating-point vector.

## Description

Create instances in JavaScript via `new Vector3(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Vector3"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `number` | [`x`](#x) |
| `number` | [`y`](#y) |
| `number` | [`z`](#z) |

## Constructors

| Signature |
| --- |
| [`new Vector3()`](#constructor-1) |
| [`new Vector3(v: Vector3)`](#constructor-2) |
| [`new Vector3(s: number)`](#constructor-3) |
| [`new Vector3(x: number, y: number, z: number)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `Vector3` | [`add(rhs: Vector3)`](#add) |
| `Vector3` | [`sub(rhs: Vector3)`](#sub) |
| `Vector3` | [`mul(rhs: Vector3 \| number)`](#mul) |
| `Vector3` | [`div(rhs: Vector3 \| number)`](#div) |
| `Vector3` | [`negate()`](#negate) |
| `boolean` | [`equals(rhs: Vector3)`](#equals) |
| `Vector3` | [`clone()`](#clone) |
| `number` | [`length()`](#length) |
| `number` | [`length_squared()`](#length-squared) |
| `Vector3` | [`normalized()`](#normalized) |
| `number` | [`dot(rhs: Vector3)`](#dot) |
| `Vector3` | [`cross(rhs: Vector3)`](#cross) |
| `number` | [`distance_to(rhs: Vector3)`](#distance-to) |
| `Vector3` | [`lerp(to: Vector3, weight: number)`](#lerp) |
| `string` | [`toString()`](#tostring) |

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

## Constructor Descriptions

### Constructor 1

`new Vector3()`

Creates an instance with Godot's default value.

### Constructor 2

`new Vector3(v: Vector3)`

Copies the given Vector3.

### Constructor 3

`new Vector3(s: number)`

Sets every component to `s`.

### Constructor 4

`new Vector3(x: number, y: number, z: number)`

Constructs an instance from `x`, `y`, and `z`.

## Method Descriptions

### add

`add(rhs: Vector3): Vector3`

Adds the argument and returns a new value.

### sub

`sub(rhs: Vector3): Vector3`

Subtracts the argument and returns a new value.

### mul

`mul(rhs: Vector3 | number): Vector3`

Multiplies by the argument and returns a new value. Vector or color arguments are multiplied component-wise; numeric arguments scale as a scalar.

### div

`div(rhs: Vector3 | number): Vector3`

Divides component-wise or by a scalar and returns a new vector.

### negate

`negate(): Vector3`

Returns a vector with all components negated.

### equals

`equals(rhs: Vector3): boolean`

Compares whether all components are equal.

### clone

`clone(): Vector3`

Returns an independent copy of the current value.

### length

`length(): number`

Returns the Euclidean length.

### length_squared

`length_squared(): number`

Returns the squared length, useful for comparing lengths.

### normalized

`normalized(): Vector3`

Returns a normalized copy.

### dot

`dot(rhs: Vector3): number`

Returns the dot product of the two vectors.

### cross

`cross(rhs: Vector3): Vector3`

Returns the cross product of the two 3D vectors.

### distance_to

`distance_to(rhs: Vector3): number`

Returns the Euclidean distance between the current position and the argument.

### lerp

`lerp(to: Vector3, weight: number): Vector3`

Linearly interpolates from the current value to `to` by `weight`. `0` corresponds to the current value and `1` to the target value.

### toString

`toString(): string`

Returns a text representation of the components.
