# Basis

三维变换的基矩阵。

## 描述

在 JavaScript 中通过 `new Basis(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Basis"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `Vector3` | [`x`](#x) |
| `Vector3` | [`y`](#y) |
| `Vector3` | [`z`](#z) |

## 构造器

| 签名 |
| --- |
| [`new Basis()`](#构造器-1) |
| [`new Basis(b: Basis)`](#构造器-2) |
| [`new Basis(q: Quaternion)`](#构造器-3) |
| [`new Basis(axis: Vector3, angle: number)`](#构造器-4) |
| [`new Basis(x: Vector3, y: Vector3, z: Vector3)`](#构造器-5) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Basis` | [`inverse()`](#inverse) |
| `Basis` | [`transposed()`](#transposed) |
| `number` | [`determinant()`](#determinant) |
| `Vector3` | [`get_scale()`](#get-scale) |
| `Vector3` | [`xform(v: Vector3)`](#xform) |

## 属性说明

### x

`x: Vector3`

X 轴的基向量。

### y

`y: Vector3`

Y 轴的基向量。

### z

`z: Vector3`

Z 轴的基向量。

## 构造器说明

### 构造器 1

`new Basis()`

创建单位值。

### 构造器 2

`new Basis(b: Basis)`

复制传入的 Basis。

### 构造器 3

`new Basis(q: Quaternion)`

由四元数的旋转构造基矩阵。

### 构造器 4

`new Basis(axis: Vector3, angle: number)`

根据旋转轴和弧度构造。

### 构造器 5

`new Basis(x: Vector3, y: Vector3, z: Vector3)`

用 `x`、`y`、`z` 构造实例。

## 方法说明

### inverse

`inverse(): Basis`

返回当前值的逆。

### transposed

`transposed(): Basis`

返回基矩阵的转置。

### determinant

`determinant(): number`

返回基矩阵的行列式。

### get_scale

`get_scale(): Vector3`

返回基矩阵各轴的缩放。

### xform

`xform(v: Vector3): Vector3`

以当前基矩阵或变换作用于向量，并返回结果。
