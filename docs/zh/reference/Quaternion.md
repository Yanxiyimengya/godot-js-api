# Quaternion

表示三维旋转的四元数。

## 描述

在 JavaScript 中通过 `new Quaternion(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Quaternion"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `number` | [`x`](#x) |
| `number` | [`y`](#y) |
| `number` | [`z`](#z) |
| `number` | [`w`](#w) |

## 构造器

| 签名 |
| --- |
| [`new Quaternion()`](#构造器-1) |
| [`new Quaternion(q: Quaternion)`](#构造器-2) |
| [`new Quaternion(basis: Basis)`](#构造器-3) |
| [`new Quaternion(axis: Vector3, angle: number)`](#构造器-4) |
| [`new Quaternion(x: number, y: number, z: number, w: number)`](#构造器-5) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Quaternion` | [`mul(rhs: Quaternion)`](#mul) |
| `Vector3` | [`mul(rhs: Vector3)`](#mul-vector3) |
| `Quaternion` | [`inverse()`](#inverse) |
| `Quaternion` | [`normalized()`](#normalized) |
| `Quaternion` | [`slerp(to: Quaternion, weight: number)`](#slerp) |
| `Vector3` | [`get_euler()`](#get-euler) |
| `boolean` | [`equals(other: Quaternion)`](#equals) |

## 属性说明

### x

`x: number`

x 分量。

### y

`y: number`

y 分量。

### z

`z: number`

z 分量。

### w

`w: number`

w 分量。

## 构造器说明

### 构造器 1

`new Quaternion()`

创建单位值。

### 构造器 2

`new Quaternion(q: Quaternion)`

复制传入的 Quaternion。

### 构造器 3

`new Quaternion(basis: Basis)`

从基矩阵提取旋转。

### 构造器 4

`new Quaternion(axis: Vector3, angle: number)`

根据旋转轴和弧度构造。

### 构造器 5

`new Quaternion(x: number, y: number, z: number, w: number)`

用 `x`、`y`、`z`、`w` 构造实例。

## 方法说明

### mul

`mul(rhs: Quaternion): Quaternion`

组合两个旋转。

### mul (Vector3)

`mul(rhs: Vector3): Vector3`

用当前四元数旋转向量，返回旋转后的向量。

### inverse

`inverse(): Quaternion`

返回当前值的逆。

### normalized

`normalized(): Quaternion`

返回归一化后的副本。

### slerp

`slerp(to: Quaternion, weight: number): Quaternion`

按 weight 对到目标四元数的旋转执行球面插值。

### get_euler

`get_euler(): Vector3`

返回以弧度表示的欧拉角。

### equals

`equals(other: Quaternion): boolean`

比较各分量是否相等。
