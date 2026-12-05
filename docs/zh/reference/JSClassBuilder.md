# JSClassBuilder

继承自 `RefCounted`

定义可由 JavaScript 实例化的宿主类。

## 描述

通过 `JSContext.define_class()` 创建。构造器回调返回实例状态，实例方法和属性回调接收该状态。每个构建器可生成一个类。

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `JSClassBuilder` | [`set_constructor(ctor: Callable)`](#method-0) |
| `JSClassBuilder` | [`add_method(name: StringName, callback: Callable)`](#method-1) |
| `JSClassBuilder` | [`add_property(name: StringName, getter: Callable, setter: Callable = Callable())`](#method-2) |
| `JSClassBuilder` | [`add_static_method(name: StringName, callback: Callable)`](#method-3) |
| `JSClassBuilder` | [`add_constant(name: StringName, value: Variant)`](#method-4) |
| `Variant` | [`build()`](#method-5) |

## 方法说明

### set_constructor {#method-0}

`set_constructor(ctor: Callable) → JSClassBuilder`

设置构造回调。回调接收 `args: Array` 并返回实例状态。

### add_method {#method-1}

`add_method(name: StringName, callback: Callable) → JSClassBuilder`

登记实例方法。回调接收实例状态和参数数组。

### add_property {#method-2}

`add_property(name: StringName, getter: Callable, setter: Callable = Callable()) → JSClassBuilder`

登记属性。getter 接收实例状态，setter 额外接收新值。省略 setter 可定义只读属性。

### add_static_method {#method-3}

`add_static_method(name: StringName, callback: Callable) → JSClassBuilder`

在构造器上登记静态方法。回调接收参数数组。

### add_constant {#method-4}

`add_constant(name: StringName, value: Variant) → JSClassBuilder`

在构造器上登记常量，值按桥接规则转换。

### build {#method-5}

`build() → Variant`

生成 `JSFunction` 构造器。失败时返回 `JSError`。

## 示例

```gdscript
var builder := ctx.define_class("Counter")
builder.set_constructor(func(args): return {"value": int(args[0])})
builder.add_property("value", func(state): return state["value"])
var ctor = builder.build()
if ctor is JSFunction:
    print(ctx.eval("new Counter(42).value"))
```
