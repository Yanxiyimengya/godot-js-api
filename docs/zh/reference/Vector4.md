# Vector4

四维浮点向量。

## 描述

在 JavaScript 中通过 `new Vector4(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Vector4"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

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
| [`new Vector4()`](#构造器-1) |
| [`new Vector4(v: Vector4)`](#构造器-2) |
| [`new Vector4(s: number)`](#构造器-3) |
| [`new Vector4(x: number, y: number, z: number, w: number)`](#构造器-4) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Vector4` | [`add(rhs: Vector4)`](#add) |
| `Vector4` | [`sub(rhs: Vector4)`](#sub) |
| `number` | [`dot(rhs: Vector4)`](#dot) |
| `Vector4` | [`normalized()`](#normalized) |
| `number` | [`length()`](#length) |
| `Vector4` | [`lerp(to: Vector4, weight: number)`](#lerp) |
| `boolean` | [`equals(rhs: Vector4)`](#equals) |
| `Vector4` | [`clone()`](#clone) |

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

`new Vector4()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new Vector4(v: Vector4)`

复制传入的 Vector4。

### 构造器 3

`new Vector4(s: number)`

将每个分量设为 s。

### 构造器 4

`new Vector4(x: number, y: number, z: number, w: number)`

用 `x`、`y`、`z`、`w` 构造实例。

## 方法说明

### add

`add(rhs: Vector4): Vector4`

与参数相加，返回新值。

### sub

`sub(rhs: Vector4): Vector4`

减去参数，返回新值。

### dot

`dot(rhs: Vector4): number`

返回两个向量的点积。

### normalized

`normalized(): Vector4`

返回归一化后的副本。

### length

`length(): number`

返回欧氏长度。

### lerp

`lerp(to: Vector4, weight: number): Vector4`

按 weight 从当前值线性插值到 to。0 对应当前值，1 对应目标值。

### equals

`equals(rhs: Vector4): boolean`

比较各分量是否相等。

### clone

`clone(): Vector4`

返回当前值的独立副本。
