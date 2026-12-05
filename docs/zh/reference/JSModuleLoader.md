# JSModuleLoader

继承自 `RefCounted`

JavaScript 模块加载器基类。

## 描述

加载过程先解析模块标识，再读取模块。GDScript 子类可以覆写两个虚方法。加载回调中应避免重入同一个上下文的求值接口。

## 属性

| 类型 | 属性 | 默认值 |
| --- | --- | --- |
| `JSBytecodeOptions` | [`bytecode_options`](#property-0) | `null` |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `String` | [`resolve_specifier(base_name: String, specifier: String)`](#method-0) |
| `String` | [`_resolve_specifier(base_name: String, specifier: String)`](#method-1)（虚方法） |
| `Variant` | [`load_module(module_name: String)`](#method-2) |
| `Variant` | [`_load_module(module_name: String)`](#method-3)（虚方法） |

## 属性说明

### bytecode_options {#property-0}

`bytecode_options: JSBytecodeOptions`

| | 方法 |
| --- | --- |
| 设置 | `set_bytecode_options()` |
| 读取 | `get_bytecode_options()` |

为从加载器返回的字节码指定验证选项。

## 方法说明

### resolve_specifier {#method-0}

`resolve_specifier(base_name: String, specifier: String) → String`

将导入名规范化为模块标识。空字符串表示无法解析。

### _resolve_specifier {#method-1}

`_resolve_specifier(base_name: String, specifier: String) → String (virtual)`

实现自定义解析。`base_name` 为发起导入的模块。

### load_module {#method-2}

`load_module(module_name: String) → Variant`

读取已解析的模块。结果可以是源码、导出字典、字节码或 `JSError`。

### _load_module {#method-3}

`_load_module(module_name: String) → Variant (virtual)`

读取指定标识的模块并返回供运行时加载的内容。
