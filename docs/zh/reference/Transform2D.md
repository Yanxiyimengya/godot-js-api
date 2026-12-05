# Transform2D

二维仿射变换。

## 描述

在 JavaScript 中通过 `new Transform2D(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Transform2D"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `Vector2` | [`x`](#x) |
| `Vector2` | [`y`](#y) |
| `Vector2` | [`origin`](#origin) |

## 构造器

| 签名 |
| --- |
| [`new Transform2D()`](#构造器-1) |
| [`new Transform2D(t: Transform2D)`](#构造器-2) |
| [`new Transform2D(rotation: number, position: Vector2)`](#构造器-3) |
| [`new Transform2D(x: Vector2, y: Vector2, origin: Vector2)`](#构造器-4) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Transform2D` | [`translated(offset: Vector2)`](#translated) |
| `Transform2D` | [`rotated(angle: number)`](#rotated) |
| `Vector2` | [`xform(v: Vector2)`](#xform) |
| `number` | [`get_rotation()`](#get-rotation) |
| `Transform2D` | [`affine_inverse()`](#affine-inverse) |

## 属性说明

### x

`x: Vector2`

X 轴的基向量。

### y

`y: Vector2`

Y 轴的基向量。

### origin

`origin: Vector2`

变换的平移分量。

## 构造器说明

### 构造器 1

`new Transform2D()`

创建单位值。

### 构造器 2

`new Transform2D(t: Transform2D)`

复制传入的 Transform2D。

### 构造器 3

`new Transform2D(rotation: number, position: Vector2)`

用 `rotation`、`position` 构造实例。

### 构造器 4

`new Transform2D(x: Vector2, y: Vector2, origin: Vector2)`

用 `x`、`y`、`origin` 构造实例。

## 方法说明

### translated

`translated(offset: Vector2): Transform2D`

返回施加平移后的变换。

### rotated

`rotated(angle: number): Transform2D`

返回绕原点旋转指定弧度后的变换。

### xform

`xform(v: Vector2): Vector2`

以当前基矩阵或变换作用于向量，并返回结果。

### get_rotation

`get_rotation(): number`

返回二维变换的旋转弧度。

### affine_inverse

`affine_inverse(): Transform2D`

返回支持缩放的仿射逆变换。
