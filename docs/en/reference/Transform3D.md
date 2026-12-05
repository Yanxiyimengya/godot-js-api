# Transform3D

A 3D affine transformation.

## Description

Create instances in JavaScript via `new Transform3D(...)`. The host installs the constructor by calling `ctx.register_builtin_types(PackedStringArray(["Transform3D"]))` or `ctx.register_all_builtin_types()`.

## Properties

| Type | Property |
| --- | --- |
| `Basis` | [`basis`](#basis) |
| `Vector3` | [`origin`](#origin) |

## Constructors

| Signature |
| --- |
| [`new Transform3D()`](#constructor-1) |
| [`new Transform3D(t: Transform3D)`](#constructor-2) |
| [`new Transform3D(basis: Basis, origin: Vector3)`](#constructor-3) |

## Methods

| Return Type | Method |
| --- | --- |
| `Transform3D` | [`translated(offset: Vector3)`](#translated) |
| `Vector3` | [`xform(v: Vector3)`](#xform) |
| `Transform3D` | [`affine_inverse()`](#affine-inverse) |

## Property Descriptions

### basis

`basis: Basis`

The 3D basis matrix of the transform.

### origin

`origin: Vector3`

The translation component of the transform.

## Constructor Descriptions

### Constructor 1

`new Transform3D()`

Creates the identity value.

### Constructor 2

`new Transform3D(t: Transform3D)`

Copies the given Transform3D.

### Constructor 3

`new Transform3D(basis: Basis, origin: Vector3)`

Constructs an instance from `basis` and `origin`.

## Method Descriptions

### translated

`translated(offset: Vector3): Transform3D`

Returns the transform with the translation applied.

### xform

`xform(v: Vector3): Vector3`

Transforms the vector by the current basis matrix or transform and returns the result.

### affine_inverse

`affine_inverse(): Transform3D`

Returns the affine inverse transform, supporting scale.
