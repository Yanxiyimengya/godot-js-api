# Rect2i

A 2D integer axis-aligned rectangle.

## Description

Create instances in JavaScript via `new Rect2i(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Rect2i"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `Vector2i` | [`position`](#position) |
| `Vector2i` | [`size`](#size) |

## Constructors

| Signature |
| --- |
| [`new Rect2i()`](#constructor-1) |
| [`new Rect2i(r: Rect2i)`](#constructor-2) |
| [`new Rect2i(position: Vector2i, size: Vector2i)`](#constructor-3) |
| [`new Rect2i(x: number, y: number, width: number, height: number)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `number` | [`get_area()`](#get-area) |
| `boolean` | [`has_point(point: Vector2i)`](#has-point) |
| `boolean` | [`equals(other: Rect2i)`](#equals) |

## Property Descriptions

### position

`position: Vector2i`

The starting position of the bounds.

### size

`size: Vector2i`

The extent dimensions along each axis.

## Constructor Descriptions

### Constructor 1

`new Rect2i()`

Creates an instance with Godot's default value.

### Constructor 2

`new Rect2i(r: Rect2i)`

Copies the given Rect2i.

### Constructor 3

`new Rect2i(position: Vector2i, size: Vector2i)`

Constructs an instance from `position` and `size`.

### Constructor 4

`new Rect2i(x: number, y: number, width: number, height: number)`

Constructs a rectangle from its top-left coordinates, width, and height.

## Method Descriptions

### get_area

`get_area(): number`

Returns the area of the rectangle.

### has_point

`has_point(point: Vector2i): boolean`

Tests whether the given point lies within the bounds.

### equals

`equals(other: Rect2i): boolean`

Compares whether all components are equal.
