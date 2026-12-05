# Vector2

A 2D floating-point vector.

## Description

Create instances in JavaScript via `new Vector2(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Vector2"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `number` | [`x`](#x) |
| `number` | [`y`](#y) |

## Constructors

| Signature |
| --- |
| [`new Vector2()`](#constructor-1) |
| [`new Vector2(v: Vector2)`](#constructor-2) |
| [`new Vector2(s: number)`](#constructor-3) |
| [`new Vector2(x: number, y: number)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `Vector2` | [`add(rhs: Vector2)`](#add) |
| `Vector2` | [`sub(rhs: Vector2)`](#sub) |
| `Vector2` | [`mul(rhs: Vector2 \| number)`](#mul) |
| `Vector2` | [`div(rhs: Vector2 \| number)`](#div) |
| `Vector2` | [`negate()`](#negate) |
| `boolean` | [`equals(rhs: Vector2)`](#equals) |
| `Vector2` | [`clone()`](#clone) |
| `number` | [`length()`](#length) |
| `number` | [`length_squared()`](#length-squared) |
| `Vector2` | [`normalized()`](#normalized) |
| `number` | [`dot(rhs: Vector2)`](#dot) |
| `number` | [`distance_to(rhs: Vector2)`](#distance-to) |
| `Vector2` | [`lerp(to: Vector2, weight: number)`](#lerp) |
| `string` | [`toString()`](#tostring) |

## Property Descriptions

### x

`x: number`

The x component.

### y

`y: number`

The y component.

## Constructor Descriptions

### Constructor 1

`new Vector2()`

Creates an instance with Godot's default value.

### Constructor 2

`new Vector2(v: Vector2)`

Copies the given Vector2.

### Constructor 3

`new Vector2(s: number)`

Sets every component to `s`.

### Constructor 4

`new Vector2(x: number, y: number)`

Constructs an instance from `x` and `y`.

## Method Descriptions

### add

`add(rhs: Vector2): Vector2`

Adds the argument and returns a new value.

### sub

`sub(rhs: Vector2): Vector2`

Subtracts the argument and returns a new value.

### mul

`mul(rhs: Vector2 | number): Vector2`

Multiplies by the argument and returns a new value. Vector or color arguments are multiplied component-wise; numeric arguments scale as a scalar.

### div

`div(rhs: Vector2 | number): Vector2`

Divides component-wise or by a scalar and returns a new vector.

### negate

`negate(): Vector2`

Returns a vector with all components negated.

### equals

`equals(rhs: Vector2): boolean`

Compares whether all components are equal.

### clone

`clone(): Vector2`

Returns an independent copy of the current value.

### length

`length(): number`

Returns the Euclidean length.

### length_squared

`length_squared(): number`

Returns the squared length, useful for comparing lengths.

### normalized

`normalized(): Vector2`

Returns a normalized copy.

### dot

`dot(rhs: Vector2): number`

Returns the dot product of the two vectors.

### distance_to

`distance_to(rhs: Vector2): number`

Returns the Euclidean distance between the current position and the argument.

### lerp

`lerp(to: Vector2, weight: number): Vector2`

Linearly interpolates from the current value to `to` by `weight`. `0` corresponds to the current value and `1` to the target value.

### toString

`toString(): string`

Returns a text representation of the components.
