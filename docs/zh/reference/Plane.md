# Plane

由法向量与距离表示的三维平面。

## 描述

在 JavaScript 中通过 `new Plane(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["Plane"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `Vector3` | [`normal`](#normal) |
| `number` | [`d`](#d) |

## 构造器

| 签名 |
| --- |
| [`new Plane()`](#构造器-1) |
| [`new Plane(p: Plane)`](#构造器-2) |
| [`new Plane(normal: Vector3, d: number)`](#构造器-3) |
| [`new Plane(a: number, b: number, c: number, d: number)`](#构造器-4) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `number` | [`distance_to(point: Vector3)`](#distance-to) |
| `Plane` | [`normalized()`](#normalized) |

## 属性说明

### normal

`normal: Vector3`

平面的法向量。

### d

`d: number`

平面方程中沿法向量的偏移量。

## 构造器说明

### 构造器 1

`new Plane()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new Plane(p: Plane)`

复制传入的 Plane。

### 构造器 3

`new Plane(normal: Vector3, d: number)`

用法向量与原点距离构造平面。

### 构造器 4

`new Plane(a: number, b: number, c: number, d: number)`

用法向量与原点距离构造平面。

## 方法说明

### distance_to

`distance_to(point: Vector3): number`

返回点到平面的有符号距离。

### normalized

`normalized(): Plane`

返回归一化后的副本。
