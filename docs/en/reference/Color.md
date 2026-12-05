# Color

RGBA components of a color.

## Description

Create instances in JavaScript via `new Color(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Color"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `number` | [`r`](#r) |
| `number` | [`g`](#g) |
| `number` | [`b`](#b) |
| `number` | [`a`](#a) |

## Constructors

| Signature |
| --- |
| [`new Color()`](#constructor-1) |
| [`new Color(c: Color)`](#constructor-2) |
| [`new Color(html: string)`](#constructor-3) |
| [`new Color(c: Color, alpha: number)`](#constructor-4) |
| [`new Color(r: number, g: number, b: number, a?: number)`](#constructor-5) |

## Methods

| Return Type | Method |
| --- | --- |
| `Color` | [`add(rhs: Color)`](#add) |
| `Color` | [`sub(rhs: Color)`](#sub) |
| `Color` | [`mul(rhs: Color \| number)`](#mul) |
| `boolean` | [`equals(rhs: Color)`](#equals) |
| `Color` | [`clone()`](#clone) |
| `Color` | [`lerp(to: Color, weight: number)`](#lerp) |
| `string` | [`to_html(withAlpha?: boolean)`](#to-html) |
| `string` | [`toString()`](#tostring) |

## Property Descriptions

### r

`r: number`

The red channel, typically using values from 0 to 1.

### g

`g: number`

The green channel, typically using values from 0 to 1.

### b

`b: number`

The blue channel, typically using values from 0 to 1.

### a

`a: number`

The alpha channel, typically using values from 0 to 1.

## Constructor Descriptions

### Constructor 1

`new Color()`

Creates an instance with Godot's default value.

### Constructor 2

`new Color(c: Color)`

Copies the given Color.

### Constructor 3

`new Color(html: string)`

Creates a color from an HTML hexadecimal color string.

### Constructor 4

`new Color(c: Color, alpha: number)`

Copies the RGB components of `c` and sets alpha to `alpha`.

### Constructor 5

`new Color(r: number, g: number, b: number, a?: number)`

Creates a color from RGBA components. Uses `1` when `a` is omitted.

## Method Descriptions

### add

`add(rhs: Color): Color`

Adds the argument and returns a new value.

### sub

`sub(rhs: Color): Color`

Subtracts the argument and returns a new value.

### mul

`mul(rhs: Color | number): Color`

Multiplies by the argument and returns a new value. Vector or color arguments are multiplied component-wise; numeric arguments scale as a scalar.

### equals

`equals(rhs: Color): boolean`

Compares whether all components are equal.

### clone

`clone(): Color`

Returns an independent copy of the current value.

### lerp

`lerp(to: Color, weight: number): Color`

Linearly interpolates from the current value to `to` by `weight`. `0` corresponds to the current value and `1` to the target value.

### to_html

`to_html(withAlpha?: boolean): string`

Returns a hexadecimal color string. `withAlpha` controls whether the alpha channel is included.

### toString

`toString(): string`

Returns a text representation of the components.
