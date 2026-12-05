# JSFunction

继承自 `RefCounted`

Godot 侧的 JavaScript 函数代理。

## 描述

函数代理绑定创建它的上下文。可从 GDScript 调用函数、构造对象，或转换为 Godot 的 `Callable`。

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `bool` | [`is_valid()`](#method-0) |
| `JSContext` | [`get_context()`](#method-1) |
| `Variant` | [`invoke(...args)`](#method-2) |
| `Variant` | [`invokev(args: Array)`](#method-3) |
| `Variant` | [`call_with_this(this_arg: Variant, args: Array = [])`](#method-4) |
| `Variant` | [`construct(args: Array = [])`](#method-5) |
| `Callable` | [`to_callable()`](#method-6) |

## 方法说明

### is_valid {#method-0}

`is_valid() → bool`

检查函数代理及所属上下文是否有效。

### get_context {#method-1}

`get_context() → JSContext`

返回函数所属的上下文。

### invoke {#method-2}

`invoke(...args) → Variant`

以变长参数调用函数。

### invokev {#method-3}

`invokev(args: Array) → Variant`

使用数组提供函数参数。

### call_with_this {#method-4}

`call_with_this(this_arg: Variant, args: Array = []) → Variant`

调用函数并显式绑定 JS 的 `this`。

### construct {#method-5}

`construct(args: Array = []) → Variant`

按 `new` 的语义调用可构造函数。

### to_callable {#method-6}

`to_callable() → Callable`

生成可连接 Godot 信号的 `Callable`。跨线程信号可采用 `CONNECT_DEFERRED`。

## 示例

```gdscript
var fn = ctx.eval("(a, b) => a + b")
if fn is JSFunction:
    print(fn.invoke(20, 22))
```
