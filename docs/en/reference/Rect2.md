# Rect2

A 2D floating-point axis-aligned rectangle.

## Description

Create instances in JavaScript via `new Rect2(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Rect2"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `Vector2` | [`position`](#position) |
| `Vector2` | [`size`](#size) |

## Constructors

| Signature |
| --- |
| [`new Rect2()`](#constructor-1) |
| [`new Rect2(r: Rect2)`](#constructor-2) |
| [`new Rect2(position: Vector2, size: Vector2)`](#constructor-3) |
| [`new Rect2(x: number, y: number, width: number, height: number)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `number` | [`get_area()`](#get-area) |
| `boolean` | [`has_point(point: Vector2)`](#has-point) |
| `boolean` | [`intersects(other: Rect2)`](#intersects) |
| `Rect2` | [`merge(other: Rect2)`](#merge) |
| `Rect2` | [`grow(amount: number)`](#grow) |
| `boolean` | [`equals(other: Rect2)`](#equals) |

## Property Descriptions

### position

`position: Vector2`

The starting position of the bounds.

### size

`size: Vector2`

The extent dimensions along each axis.

## Constructor Descriptions

### Constructor 1

`new Rect2()`

Creates an instance with Godot's default value.

### Constructor 2

`new Rect2(r: Rect2)`

Copies the given Rect2.

### Constructor 3

`new Rect2(position: Vector2, size: Vector2)`

Constructs an instance from `position` and `size`.

### Constructor 4

`new Rect2(x: number, y: number, width: number, height: number)`

Constructs a rectangle from its top-left coordinates, width, and height.

## Method Descriptions

### get_area

`get_area(): number`

Returns the area of the rectangle.

### has_point

`has_point(point: Vector2): boolean`

Tests whether the given point lies within the bounds.

### intersects

`intersects(other: Rect2): boolean`

Tests whether the two bounds intersect.

### merge

`merge(other: Rect2): Rect2`

Returns the smallest bounding rectangle that contains both bounds.

### grow

`grow(amount: number): Rect2`

Expands all sides of the rectangle outward by `amount` (negative values shrink it), returning a new rectangle.

### equals

`equals(other: Rect2): boolean`

Compares whether all components are equal.
