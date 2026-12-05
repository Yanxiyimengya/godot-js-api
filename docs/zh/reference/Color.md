# Color

颜色的 RGBA 分量。

## 描述

在 JavaScript 中通过 `new Color(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Color"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `number` | [`r`](#r) |
| `number` | [`g`](#g) |
| `number` | [`b`](#b) |
| `number` | [`a`](#a) |

## 构造器

| 签名 |
| --- |
| [`new Color()`](#构造器-1) |
| [`new Color(c: Color)`](#构造器-2) |
| [`new Color(html: string)`](#构造器-3) |
| [`new Color(c: Color, alpha: number)`](#构造器-4) |
| [`new Color(r: number, g: number, b: number, a?: number)`](#构造器-5) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `Color` | [`add(rhs: Color)`](#add) |
| `Color` | [`sub(rhs: Color)`](#sub) |
| `Color` | [`mul(rhs: Color \| number)`](#mul) |
| `boolean` | [`equals(rhs: Color)`](#equals) |
| `Color` | [`clone()`](#clone) |
| `Color` | [`lerp(to: Color, weight: number)`](#lerp) |
| `string` | [`to_html(withAlpha?: boolean)`](#to-html) |
| `string` | [`toString()`](#tostring) |

## 属性说明

### r

`r: number`

红色通道，通常使用 0 到 1 的值。

### g

`g: number`

绿色通道，通常使用 0 到 1 的值。

### b

`b: number`

蓝色通道，通常使用 0 到 1 的值。

### a

`a: number`

Alpha通道，通常使用 0 到 1 的值。

## 构造器说明

### 构造器 1

`new Color()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new Color(c: Color)`

复制传入的 Color。

### 构造器 3

`new Color(html: string)`

从 HTML 十六进制颜色字符串创建颜色。

### 构造器 4

`new Color(c: Color, alpha: number)`

复制 c 的 RGB 分量，并将 Alpha 设为 alpha。

### 构造器 5

`new Color(r: number, g: number, b: number, a?: number)`

按 RGBA 分量创建颜色。省略 a 时使用 1。

## 方法说明

### add

`add(rhs: Color): Color`

与参数相加，返回新值。

### sub

`sub(rhs: Color): Color`

减去参数，返回新值。

### mul

`mul(rhs: Color | number): Color`

与参数相乘，返回新值。向量或颜色参数按分量计算，数值参数按标量缩放。

### equals

`equals(rhs: Color): boolean`

比较各分量是否相等。

### clone

`clone(): Color`

返回当前值的独立副本。

### lerp

`lerp(to: Color, weight: number): Color`

按 weight 从当前值线性插值到 to。0 对应当前值，1 对应目标值。

### to_html

`to_html(withAlpha?: boolean): string`

返回十六进制颜色字符串。withAlpha 控制是否包含 Alpha 通道。

### toString

`toString(): string`

返回各分量的文本表示。
