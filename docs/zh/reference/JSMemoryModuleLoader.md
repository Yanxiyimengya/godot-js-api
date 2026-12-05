# JSMemoryModuleLoader

继承自 [JSModuleLoader](./JSModuleLoader.md)

在内存中存放源码或字节码模块。

## 描述

用名称登记模块后，将加载器赋给 `runtime.module_loader`。已实例化的模块随所属上下文存续。

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `void` | [`put_source(name: String, code: String)`](#method-0) |
| `void` | [`put_bytecode(name: String, bytes: PackedByteArray)`](#method-1) |
| `bool` | [`has_module(name: String)`](#method-2) |
| `bool` | [`remove_module(name: String)`](#method-3) |
| `void` | [`clear()`](#method-4) |

## 方法说明

### put_source {#method-0}

`put_source(name: String, code: String) → void`

按名称写入或替换模块源码。

### put_bytecode {#method-1}

`put_bytecode(name: String, bytes: PackedByteArray) → void`

登记模块字节码。导入时执行验证。

### has_module {#method-2}

`has_module(name: String) → bool`

检查内存中是否登记了该模块。

### remove_module {#method-3}

`remove_module(name: String) → bool`

移除指定名称的登记，返回是否移除成功。

### clear {#method-4}

`clear() → void`

清空已登记模块。

## 示例

```gdscript
var loader := JSMemoryModuleLoader.new()
loader.put_source("entry.mjs", "export const score = 42;")
runtime.module_loader = loader
var result = ctx.eval_file("entry.mjs")
```
