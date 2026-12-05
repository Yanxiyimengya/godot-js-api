# Vector4i

四维整数向量。

## 描述

在 JavaScript 中通过 `new Vector4i(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Vector4i"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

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
| [`new Vector4i()`](#构造器-1) |
| [`new Vector4i(v: Vector4i)`](#构造器-2) |
| [`new Vector4i(s: number)`](#构造器-3) |
| [`new Vector4i(x: number, y: number, z: number, w: number)`](#构造器-4) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Vector4i` | [`add(rhs: Vector4i)`](#add) |
| `boolean` | [`equals(rhs: Vector4i)`](#equals) |

## 属性说明

### x

`x: number`

x 分量。使用整数值。

### y

`y: number`

y 分量。使用整数值。

### z

`z: number`

z 分量。使用整数值。

### w

`w: number`

w 分量。使用整数值。

## 构造器说明

### 构造器 1

`new Vector4i()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new Vector4i(v: Vector4i)`

复制传入的 Vector4i。

### 构造器 3

`new Vector4i(s: number)`

将每个分量设为 s。

### 构造器 4

`new Vector4i(x: number, y: number, z: number, w: number)`

用 `x`、`y`、`z`、`w` 构造实例。

## 方法说明

### add

`add(rhs: Vector4i): Vector4i`

与参数相加，返回新值。

### equals

`equals(rhs: Vector4i): boolean`

比较各分量是否相等。
