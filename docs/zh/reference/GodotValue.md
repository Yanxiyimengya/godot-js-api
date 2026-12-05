# GodotValue

在 JavaScript 中保留 Godot 原生值类型的代理。

## 描述

用于桥接 `RID`、`Signal`、`Projection` 和 Packed 数组。通过代理连接的 JS 信号回调在上下文销毁时解除。

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `string` | [`get_type_name()`](#method-0) |
| `any` | [`call(method, ...args)`](#method-1) |
| `any` | [`get(member)`](#method-2) |
| `void` | [`set(member, value)`](#method-3) |
| `any` | [`get_at(index)`](#method-4) |
| `void` | [`set_at(index, value)`](#method-5) |

## 方法说明

### get_type_name {#method-0}

`get_type_name() → string`

返回 Godot 类型名。

### call {#method-1}

`call(method, ...args) → any`

调用原生值的方法。错误的方法名或参数会引发 JS 异常。

### get {#method-2}

`get(member) → any`

读取原生值的命名成员。

### set {#method-3}

`set(member, value)`

将转换后的值写入原生值的命名成员。

### get_at {#method-4}

`get_at(index) → any`

读取支持索引的原生值。越界会引发异常。

### set_at {#method-5}

`set_at(index, value)`

写入支持索引的原生值。Packed 数组代理修改自己的副本。
