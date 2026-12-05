# Vector2i

A 2D integer vector.

## Description

Create instances in JavaScript via `new Vector2i(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Vector2i"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `number` | [`x`](#x) |
| `number` | [`y`](#y) |

## Constructors

| Signature |
| --- |
| [`new Vector2i()`](#constructor-1) |
| [`new Vector2i(v: Vector2i)`](#constructor-2) |
| [`new Vector2i(s: number)`](#constructor-3) |
| [`new Vector2i(x: number, y: number)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `Vector2i` | [`add(rhs: Vector2i)`](#add) |
| `Vector2i` | [`sub(rhs: Vector2i)`](#sub) |
| `Vector2i` | [`mul(rhs: Vector2i \| number)`](#mul) |
| `boolean` | [`equals(rhs: Vector2i)`](#equals) |
| `Vector2i` | [`clone()`](#clone) |
| `number` | [`length()`](#length) |
| `string` | [`toString()`](#tostring) |

## Property Descriptions

### x

`x: number`

The x component. Uses an integer value.

### y

`y: number`

The y component. Uses an integer value.

## Constructor Descriptions

### Constructor 1

`new Vector2i()`

Creates an instance with Godot's default value.

### Constructor 2

`new Vector2i(v: Vector2i)`

Copies the given Vector2i.

### Constructor 3

`new Vector2i(s: number)`

Sets every component to `s`.

### Constructor 4

`new Vector2i(x: number, y: number)`

Constructs an instance from `x` and `y`.

## Method Descriptions

### add

`add(rhs: Vector2i): Vector2i`

Adds the argument and returns a new value.

### sub

`sub(rhs: Vector2i): Vector2i`

Subtracts the argument and returns a new value.

### mul

`mul(rhs: Vector2i | number): Vector2i`

Multiplies by the argument and returns a new value. Vector or color arguments are multiplied component-wise; numeric arguments scale as a scalar.

### equals

`equals(rhs: Vector2i): boolean`

Compares whether all components are equal.

### clone

`clone(): Vector2i`

Returns an independent copy of the current value.

### length

`length(): number`

Returns the Euclidean length.

### toString

`toString(): string`

Returns a text representation of the components.
