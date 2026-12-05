# Vector2

二维浮点向量。

## 描述

在 JavaScript 中通过 `new Vector2(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Vector2"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `number` | [`x`](#x) |
| `number` | [`y`](#y) |

## 构造器

| 签名 |
| --- |
| [`new Vector2()`](#构造器-1) |
| [`new Vector2(v: Vector2)`](#构造器-2) |
| [`new Vector2(s: number)`](#构造器-3) |
| [`new Vector2(x: number, y: number)`](#构造器-4) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Vector2` | [`add(rhs: Vector2)`](#add) |
| `Vector2` | [`sub(rhs: Vector2)`](#sub) |
| `Vector2` | [`mul(rhs: Vector2 \| number)`](#mul) |
| `Vector2` | [`div(rhs: Vector2 \| number)`](#div) |
| `Vector2` | [`negate()`](#negate) |
| `boolean` | [`equals(rhs: Vector2)`](#equals) |
| `Vector2` | [`clone()`](#clone) |
| `number` | [`length()`](#length) |
| `number` | [`length_squared()`](#length-squared) |
| `Vector2` | [`normalized()`](#normalized) |
| `number` | [`dot(rhs: Vector2)`](#dot) |
| `number` | [`distance_to(rhs: Vector2)`](#distance-to) |
| `Vector2` | [`lerp(to: Vector2, weight: number)`](#lerp) |
| `string` | [`toString()`](#tostring) |

## 属性说明

### x

`x: number`

x 分量。

### y

`y: number`

y 分量。

## 构造器说明

### 构造器 1

`new Vector2()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new Vector2(v: Vector2)`

复制传入的 Vector2。

### 构造器 3

`new Vector2(s: number)`

将每个分量设为 s。

### 构造器 4

`new Vector2(x: number, y: number)`

用 `x`、`y` 构造实例。

## 方法说明

### add

`add(rhs: Vector2): Vector2`

与参数相加，返回新值。

### sub

`sub(rhs: Vector2): Vector2`

减去参数，返回新值。

### mul

`mul(rhs: Vector2 | number): Vector2`

与参数相乘，返回新值。向量或颜色参数按分量计算，数值参数按标量缩放。

### div

`div(rhs: Vector2 | number): Vector2`

按分量或按标量相除，返回新向量。

### negate

`negate(): Vector2`

返回各分量取反的向量。

### equals

`equals(rhs: Vector2): boolean`

比较各分量是否相等。

### clone

`clone(): Vector2`

返回当前值的独立副本。

### length

`length(): number`

返回欧氏长度。

### length_squared

`length_squared(): number`

返回长度的平方，可用于比较长短。

### normalized

`normalized(): Vector2`

返回归一化后的副本。

### dot

`dot(rhs: Vector2): number`

返回两个向量的点积。

### distance_to

`distance_to(rhs: Vector2): number`

返回当前位置与参数之间的欧氏距离。

### lerp

`lerp(to: Vector2, weight: number): Vector2`

按 weight 从当前值线性插值到 to。0 对应当前值，1 对应目标值。

### toString

`toString(): string`

返回各分量的文本表示。
