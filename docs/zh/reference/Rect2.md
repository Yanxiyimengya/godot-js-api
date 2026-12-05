# Rect2

二维浮点轴对齐矩形。

## 描述

在 JavaScript 中通过 `new Rect2(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Rect2"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `Vector2` | [`position`](#position) |
| `Vector2` | [`size`](#size) |

## 构造器

| 签名 |
| --- |
| [`new Rect2()`](#构造器-1) |
| [`new Rect2(r: Rect2)`](#构造器-2) |
| [`new Rect2(position: Vector2, size: Vector2)`](#构造器-3) |
| [`new Rect2(x: number, y: number, width: number, height: number)`](#构造器-4) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `number` | [`get_area()`](#get-area) |
| `boolean` | [`has_point(point: Vector2)`](#has-point) |
| `boolean` | [`intersects(other: Rect2)`](#intersects) |
| `Rect2` | [`merge(other: Rect2)`](#merge) |
| `Rect2` | [`grow(amount: number)`](#grow) |
| `boolean` | [`equals(other: Rect2)`](#equals) |

## 属性说明

### position

`position: Vector2`

范围的起始位置。

### size

`size: Vector2`

各轴上的范围尺寸。

## 构造器说明

### 构造器 1

`new Rect2()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new Rect2(r: Rect2)`

复制传入的 Rect2。

### 构造器 3

`new Rect2(position: Vector2, size: Vector2)`

用 `position`、`size` 构造实例。

### 构造器 4

`new Rect2(x: number, y: number, width: number, height: number)`

用左上角坐标及宽、高构造矩形。

## 方法说明

### get_area

`get_area(): number`

返回矩形的面积。

### has_point

`has_point(point: Vector2): boolean`

测试给定点是否位于范围内。

### intersects

`intersects(other: Rect2): boolean`

测试两个范围是否相交。

### merge

`merge(other: Rect2): Rect2`

返回同时包含两个范围的最小包围范围。

### grow

`grow(amount: number): Rect2`

将矩形各边向外扩张 amount，负值会收缩，返回新的矩形。

### equals

`equals(other: Rect2): boolean`

比较各分量是否相等。
