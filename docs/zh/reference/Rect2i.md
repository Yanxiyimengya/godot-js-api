# Rect2i

二维整数轴对齐矩形。

## 描述

在 JavaScript 中通过 `new Rect2i(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Rect2i"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `Vector2i` | [`position`](#position) |
| `Vector2i` | [`size`](#size) |

## 构造器

| 签名 |
| --- |
| [`new Rect2i()`](#构造器-1) |
| [`new Rect2i(r: Rect2i)`](#构造器-2) |
| [`new Rect2i(position: Vector2i, size: Vector2i)`](#构造器-3) |
| [`new Rect2i(x: number, y: number, width: number, height: number)`](#构造器-4) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `number` | [`get_area()`](#get-area) |
| `boolean` | [`has_point(point: Vector2i)`](#has-point) |
| `boolean` | [`equals(other: Rect2i)`](#equals) |

## 属性说明

### position

`position: Vector2i`

范围的起始位置。

### size

`size: Vector2i`

各轴上的范围尺寸。

## 构造器说明

### 构造器 1

`new Rect2i()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new Rect2i(r: Rect2i)`

复制传入的 Rect2i。

### 构造器 3

`new Rect2i(position: Vector2i, size: Vector2i)`

用 `position`、`size` 构造实例。

### 构造器 4

`new Rect2i(x: number, y: number, width: number, height: number)`

用左上角坐标及宽、高构造矩形。

## 方法说明

### get_area

`get_area(): number`

返回矩形的面积。

### has_point

`has_point(point: Vector2i): boolean`

测试给定点是否位于范围内。

### equals

`equals(other: Rect2i): boolean`

比较各分量是否相等。
