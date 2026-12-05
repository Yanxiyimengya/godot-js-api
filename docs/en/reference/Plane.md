# Plane

A 3D plane defined by a normal vector and a distance.

## Description

Create instances in JavaScript via `new Plane(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Plane"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `Vector3` | [`normal`](#normal) |
| `number` | [`d`](#d) |

## Constructors

| Signature |
| --- |
| [`new Plane()`](#constructor-1) |
| [`new Plane(p: Plane)`](#constructor-2) |
| [`new Plane(normal: Vector3, d: number)`](#constructor-3) |
| [`new Plane(a: number, b: number, c: number, d: number)`](#constructor-4) |

## Methods

| Return Type | Method |
| --- | --- |
| `number` | [`distance_to(point: Vector3)`](#distance-to) |
| `Plane` | [`normalized()`](#normalized) |

## Property Descriptions

### normal

`normal: Vector3`

The normal vector of the plane.

### d

`d: number`

The offset along the normal vector in the plane equation.

## Constructor Descriptions

### Constructor 1

`new Plane()`

Creates an instance with Godot's default value.

### Constructor 2

`new Plane(p: Plane)`

Copies the given Plane.

### Constructor 3

`new Plane(normal: Vector3, d: number)`

Constructs a plane from a normal vector and a distance from the origin.

### Constructor 4

`new Plane(a: number, b: number, c: number, d: number)`

Constructs a plane from normal components `(a, b, c)` and distance `d` from the origin.

## Method Descriptions

### distance_to

`distance_to(point: Vector3): number`

Returns the signed distance from the point to the plane.

### normalized

`normalized(): Plane`

Returns a normalized copy.
