# AABB

三维轴对齐包围盒。

## 描述

在 JavaScript 中通过 `new AABB(...)` 创建实例。由宿主调用 `ctx.register_builtin_types(PackedStringArray(["AABB"]))` 或 `ctx.register_all_builtin_types()` 安装构造器。

## 属性

| 类型 | 属性 |
| --- | --- |
| `Vector3` | [`position`](#position) |
| `Vector3` | [`size`](#size) |

## 构造器

| 签名 |
| --- |
| [`new AABB()`](#构造器-1) |
| [`new AABB(a: AABB)`](#构造器-2) |
| [`new AABB(position: Vector3, size: Vector3)`](#构造器-3) |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `number` | [`get_volume()`](#get-volume) |
| `boolean` | [`has_point(point: Vector3)`](#has-point) |
| `boolean` | [`intersects(other: AABB)`](#intersects) |
| `AABB` | [`merge(other: AABB)`](#merge) |

## 属性说明

### position

`position: Vector3`

范围的起始位置。

### size

`size: Vector3`

各轴上的范围尺寸。

## 构造器说明

### 构造器 1

`new AABB()`

使用 Godot 的默认值创建实例。

### 构造器 2

`new AABB(a: AABB)`

复制传入的 AABB。

### 构造器 3

`new AABB(position: Vector3, size: Vector3)`

用 `position`、`size` 构造实例。

## 方法说明

### get_volume

`get_volume(): number`

返回包围盒的体积。

### has_point

`has_point(point: Vector3): boolean`

测试给定点是否位于范围内。

### intersects

`intersects(other: AABB): boolean`

测试两个范围是否相交。

### merge

`merge(other: AABB): AABB`

返回同时包含两个范围的最小包围范围。
