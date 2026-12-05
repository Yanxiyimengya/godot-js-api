# Vector2i

二维整数向量。

## 描述

在 JavaScript 中通过 `new Vector2i(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Vector2i"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `number` | [`x`](#x) |
| `number` | [`y`](#y) |

## 构造器

| 签名 |
| --- |
| [`new Vector2i()`](#构造器-1) |
| [`new Vector2i(v: Vector2i)`](#构造器-2) |
| [`new Vector2i(s: number)`](#构造器-3) |
| [`new Vector2i(x: number, y: number)`](#构造器-4) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Vector2i` | [`add(rhs: Vector2i)`](#add) |
| `Vector2i` | [`sub(rhs: Vector2i)`](#sub) |
| `Vector2i` | [`mul(rhs: Vector2i \| number)`](#mul) |
| `boolean` | [`equals(rhs: Vector2i)`](#equals) |
| `Vector2i` | [`clone()`](#clone) |
| `number` | [`length()`](#length) |
| `string` | [`toString()`](#tostring) |

## 属性说明

### x

`x: number`

x 分量。使用整数值。

### y

`y: number`

y 分量。使用整数值。

## 构造器说明

### 构造器 1

`new Vector2i()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new Vector2i(v: Vector2i)`

复制传入的 Vector2i。

### 构造器 3

`new Vector2i(s: number)`

将每个分量设为 s。

### 构造器 4

`new Vector2i(x: number, y: number)`

用 `x`、`y` 构造实例。

## 方法说明

### add

`add(rhs: Vector2i): Vector2i`

与参数相加，返回新值。

### sub

`sub(rhs: Vector2i): Vector2i`

减去参数，返回新值。

### mul

`mul(rhs: Vector2i | number): Vector2i`

与参数相乘，返回新值。向量或颜色参数按分量计算，数值参数按标量缩放。

### equals

`equals(rhs: Vector2i): boolean`

比较各分量是否相等。

### clone

`clone(): Vector2i`

返回当前值的独立副本。

### length

`length(): number`

返回欧氏长度。

### toString

`toString(): string`

返回各分量的文本表示。
