# Vector3i

三维整数向量。

## 描述

在 JavaScript 中通过 `new Vector3i(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Vector3i"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `number` | [`x`](#x) |
| `number` | [`y`](#y) |
| `number` | [`z`](#z) |

## 构造器

| 签名 |
| --- |
| [`new Vector3i()`](#构造器-1) |
| [`new Vector3i(v: Vector3i)`](#构造器-2) |
| [`new Vector3i(s: number)`](#构造器-3) |
| [`new Vector3i(x: number, y: number, z: number)`](#构造器-4) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Vector3i` | [`add(rhs: Vector3i)`](#add) |
| `Vector3i` | [`sub(rhs: Vector3i)`](#sub) |
| `boolean` | [`equals(rhs: Vector3i)`](#equals) |
| `Vector3i` | [`clone()`](#clone) |
| `string` | [`toString()`](#tostring) |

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

## 构造器说明

### 构造器 1

`new Vector3i()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new Vector3i(v: Vector3i)`

复制传入的 Vector3i。

### 构造器 3

`new Vector3i(s: number)`

将每个分量设为 s。

### 构造器 4

`new Vector3i(x: number, y: number, z: number)`

用 `x`、`y`、`z` 构造实例。

## 方法说明

### add

`add(rhs: Vector3i): Vector3i`

与参数相加，返回新值。

### sub

`sub(rhs: Vector3i): Vector3i`

减去参数，返回新值。

### equals

`equals(rhs: Vector3i): boolean`

比较各分量是否相等。

### clone

`clone(): Vector3i`

返回当前值的独立副本。

### toString

`toString(): string`

返回各分量的文本表示。
