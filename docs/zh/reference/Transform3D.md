# Transform3D

三维仿射变换。

## 描述

在 JavaScript 中通过 `new Transform3D(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Transform3D"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `Basis` | [`basis`](#basis) |
| `Vector3` | [`origin`](#origin) |

## 构造器

| 签名 |
| --- |
| [`new Transform3D()`](#构造器-1) |
| [`new Transform3D(t: Transform3D)`](#构造器-2) |
| [`new Transform3D(basis: Basis, origin: Vector3)`](#构造器-3) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Transform3D` | [`translated(offset: Vector3)`](#translated) |
| `Vector3` | [`xform(v: Vector3)`](#xform) |
| `Transform3D` | [`affine_inverse()`](#affine-inverse) |

## 属性说明

### basis

`basis: Basis`

变换的三维基矩阵。

### origin

`origin: Vector3`

变换的平移分量。

## 构造器说明

### 构造器 1

`new Transform3D()`

创建单位值。

### 构造器 2

`new Transform3D(t: Transform3D)`

复制传入的 Transform3D。

### 构造器 3

`new Transform3D(basis: Basis, origin: Vector3)`

用 `basis`、`origin` 构造实例。

## 方法说明

### translated

`translated(offset: Vector3): Transform3D`

返回施加平移后的变换。

### xform

`xform(v: Vector3): Vector3`

以当前基矩阵或变换作用于向量，并返回结果。

### affine_inverse

`affine_inverse(): Transform3D`

返回支持缩放的仿射逆变换。
