# JSObject

继承自 `RefCounted`

Godot 侧的 JavaScript 对象代理。

## 描述

类实例和模块命名空间可以作为代理返回。在静态类型化的 GDScript 中，使用属性与方法代理接口访问 JS 成员。

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `bool` | [`is_valid()`](#method-0) |
| `JSContext` | [`get_context()`](#method-1) |
| `Variant` | [`get_property(name: StringName)`](#method-2) |
| `bool` | [`set_property(name: StringName, value: Variant)`](#method-3) |
| `bool` | [`has_property(name: StringName)`](#method-4) |
| `bool` | [`delete_property(name: StringName)`](#method-5) |
| `PackedStringArray` | [`get_own_property_names()`](#method-6) |
| `Variant` | [`call_method(method_name: StringName, args: Array = [])`](#method-7) |
| `bool` | [`is_array()`](#method-8) |
| `bool` | [`instanceof_class(constructor: JSFunction)`](#method-9) |
| `Dictionary` | [`to_dictionary(max_depth: int = 8)`](#method-10) |
| `Array` | [`to_array(max_depth: int = 8)`](#method-11) |

## 方法说明

### is_valid {#method-0}

`is_valid() → bool`

检查对象代理及其上下文是否有效。

### get_context {#method-1}

`get_context() → JSContext`

返回所属上下文。

### get_property {#method-2}

`get_property(name: StringName) → Variant`

获取属性，执行 JS 属性读取语义，包括 getter。

### set_property {#method-3}

`set_property(name: StringName, value: Variant) → bool`

写入转换后的属性值，返回是否成功。

### has_property {#method-4}

`has_property(name: StringName) → bool`

检查对象或其原型是否提供指定属性。

### delete_property {#method-5}

`delete_property(name: StringName) → bool`

删除该对象的指定属性。

### get_own_property_names {#method-6}

`get_own_property_names() → PackedStringArray`

列出对象自身的属性名。

### call_method {#method-7}

`call_method(method_name: StringName, args: Array = []) → Variant`

调用指定方法，将 JS 的 `this` 绑定到对象本身。

### is_array {#method-8}

`is_array() → bool`

检查代理指向的 JS 对象是否是数组。

### instanceof_class {#method-9}

`instanceof_class(constructor: JSFunction) → bool`

以指定构造器判断 JS 的 `instanceof` 关系。

### to_dictionary {#method-10}

`to_dictionary(max_depth: int = 8) → Dictionary`

复制属性到字典。最大深度为 32，转换失败返回空字典并报告错误。

### to_array {#method-11}

`to_array(max_depth: int = 8) → Array`

复制 JS 数组。最大深度为 32，转换失败返回空数组并报告错误。

## 示例

```gdscript
var obj = ctx.eval("new (class { get score() { return 42; } })()")
if obj is JSObject:
    print(obj.get_property("score"))
```
