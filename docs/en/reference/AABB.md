# AABB

A 3D axis-aligned bounding box.

## Description

Create instances in JavaScript via `new AABB(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["AABB"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `Vector3` | [`position`](#position) |
| `Vector3` | [`size`](#size) |

## Constructors

| Signature |
| --- |
| [`new AABB()`](#constructor-1) |
| [`new AABB(a: AABB)`](#constructor-2) |
| [`new AABB(position: Vector3, size: Vector3)`](#constructor-3) |

## Methods

| Return Type | Method |
| --- | --- |
| `number` | [`get_volume()`](#get-volume) |
| `boolean` | [`has_point(point: Vector3)`](#has-point) |
| `boolean` | [`intersects(other: AABB)`](#intersects) |
| `AABB` | [`merge(other: AABB)`](#merge) |

## Property Descriptions

### position

`position: Vector3`

The starting position of the bounds.

### size

`size: Vector3`

The extent dimensions along each axis.

## Constructor Descriptions

### Constructor 1

`new AABB()`

Creates an instance with Godot's default value.

### Constructor 2

`new AABB(a: AABB)`

Copies the given AABB.

### Constructor 3

`new AABB(position: Vector3, size: Vector3)`

Constructs an instance from `position` and `size`.

## Method Descriptions

### get_volume

`get_volume(): number`

Returns the volume of the bounding box.

### has_point

`has_point(point: Vector3): boolean`

Tests whether the given point lies within the bounds.

### intersects

`intersects(other: AABB): boolean`

Tests whether the two bounds intersect.

### merge

`merge(other: AABB): AABB`

Returns the smallest bounding box that contains both bounds.
