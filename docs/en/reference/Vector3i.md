# Vector3i

A 3D integer vector.

## Description

Create instances in JavaScript via `new Vector3i(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Vector3i"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `number` | [`x`](#x) |
| `number` | [`y`](#y) |
| `number` | [`z`](#z) |

## Constructors

| Signature |
| --- |
| [`new Vector3i()`](#constructor-1) |
| [`new Vector3i(v: Vector3i)`](#constructor-2) |
| [`new Vector3i(s: number)`](#constructor-3) |
| [`new Vector3i(x: number, y: number, z: number)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `Vector3i` | [`add(rhs: Vector3i)`](#add) |
| `Vector3i` | [`sub(rhs: Vector3i)`](#sub) |
| `boolean` | [`equals(rhs: Vector3i)`](#equals) |
| `Vector3i` | [`clone()`](#clone) |
| `string` | [`toString()`](#tostring) |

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

## Constructor Descriptions

### Constructor 1

`new Vector3i()`

Creates an instance with Godot's default value.

### Constructor 2

`new Vector3i(v: Vector3i)`

Copies the given Vector3i.

### Constructor 3

`new Vector3i(s: number)`

Sets every component to `s`.

### Constructor 4

`new Vector3i(x: number, y: number, z: number)`

Constructs an instance from `x`, `y`, and `z`.

## Method Descriptions

### add

`add(rhs: Vector3i): Vector3i`

Adds the argument and returns a new value.

### sub

`sub(rhs: Vector3i): Vector3i`

Subtracts the argument and returns a new value.

### equals

`equals(rhs: Vector3i): boolean`

Compares whether all components are equal.

### clone

`clone(): Vector3i`

Returns an independent copy of the current value.

### toString

`toString(): string`

Returns a text representation of the components.
