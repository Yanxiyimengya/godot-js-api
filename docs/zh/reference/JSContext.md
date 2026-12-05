# JSContext

继承自 `RefCounted`

管理一套 JS 全局对象、模块与 Godot 对象访问规则。

## 描述

用 `JSContext.new()` 创建独占上下文，也可以通过 `JSRuntime.create_context()` 接入共享的运行时。求值结果按[类型转换规则](../guide/types.md)返回。

## 属性

| 类型 | 属性 | 默认值 |
| --- | --- | --- |
| `bool` | [`int64_as_bigint`](#property-0) | `false` |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `JSContext` | [`static create_with_runtime(runtime: JSRuntime, capabilities: int = JSRuntime.CAP_DEFAULT)`](#method-0) |
| `JSRuntime` | [`get_runtime()`](#method-1) |
| `JSObject` | [`get_global_object()`](#method-2) |
| `bool` | [`is_disposed()`](#method-3) |
| `void` | [`dispose()`](#method-4) |
| `Variant` | [`eval(code: String, filename: String = "<eval>")`](#method-5) |
| `Variant` | [`eval_module(code: String, module_name: String)`](#method-6) |
| `Variant` | [`eval_file(path: String, as_module: bool = true)`](#method-7) |
| `Variant` | [`compile_script(code: String, filename: String = "<script>")`](#method-8) |
| `Variant` | [`compile_module(code: String, module_name: String)`](#method-9) |
| `PackedByteArray` | [`sign_bytecode(bytecode: PackedByteArray, key: PackedByteArray)`](#method-10) |
| `Variant` | [`eval_bytecode(bytecode: PackedByteArray, options: JSBytecodeOptions = null)`](#method-11) |
| `bool` | [`set_global(name: StringName, value: Variant)`](#method-12) |
| `Variant` | [`get_global(name: StringName)`](#method-13) |
| `bool` | [`has_global(name: StringName)`](#method-14) |
| `bool` | [`delete_global(name: StringName)`](#method-15) |
| `Error` | [`register_module(module_name: String, exports: Dictionary)`](#method-16) |
| `Error` | [`register_module_source(module_name: String, source_code: String)`](#method-17) |
| `Error` | [`register_module_bytecode(module_name: String, bytecode: PackedByteArray, options: JSBytecodeOptions = null)`](#method-18) |
| `bool` | [`unregister_module(module_name: String)`](#method-19) |
| `bool` | [`has_registered_module(module_name: String)`](#method-20) |
| `Error` | [`register_builtin_types(type_names: PackedStringArray)`](#method-21) |
| `void` | [`register_all_builtin_types()`](#method-22) |
| `Error` | [`expose_script_class(js_class_name: StringName, script: Script)`](#method-23) |
| `JSClassBuilder` | [`define_class(js_class_name: StringName, register_as_global: bool = true)`](#method-24) |
| `void` | [`set_excluded_members(members: PackedStringArray)`](#method-25) |

## 信号

| 签名 |
| --- |
| [`error_occurred(error: JSError)`](#signal-0) |

## 信号说明

### error_occurred {#signal-0}

`error_occurred(error: JSError)`

上下文报告求值、代理调用或异步执行错误时发出。同步调用也可直接检查返回的 `JSError`。

## 属性说明

### int64_as_bigint {#property-0}

`int64_as_bigint: bool`

| | 方法 |
| --- | --- |
| 设置 | `set_int64_as_bigint()` |
| 读取 | `get_int64_as_bigint()` |

开启后，把 Godot 整数以 JS `bigint` 传入，保留有符号 64 位整数精度。

## 方法说明

### static create_with_runtime {#method-0}

`static create_with_runtime(runtime: JSRuntime, capabilities: int = JSRuntime.CAP_DEFAULT) → JSContext`

为已有非独占运行时创建上下文。

### get_runtime {#method-1}

`get_runtime() → JSRuntime`

返回所属运行时。

### get_global_object {#method-2}

`get_global_object() → JSObject`

返回 `globalThis` 的对象代理。

### is_disposed {#method-3}

`is_disposed() → bool`

检查上下文是否已请求销毁。

### dispose {#method-4}

`dispose() → void`

释放上下文并使所属代理失效。

### eval {#method-5}

`eval(code: String, filename: String = "<eval>") → Variant`

执行普通脚本。文件名用于错误定位，失败时返回 `JSError`。

### eval_module {#method-6}

`eval_module(code: String, module_name: String) → Variant`

执行 ES 模块。返回模块命名空间、等待结算的 `JSPromise` 或 `JSError`。

### eval_file {#method-7}

`eval_file(path: String, as_module: bool = true) → Variant`

通过运行时模块加载器读取入口，按模块或普通脚本求值。

### compile_script {#method-8}

`compile_script(code: String, filename: String = "<script>") → Variant`

编译普通脚本，返回 `PackedByteArray` 或 `JSError`。

### compile_module {#method-9}

`compile_module(code: String, module_name: String) → Variant`

编译可供模块加载器使用的字节码包。

### sign_bytecode {#method-10}

`sign_bytecode(bytecode: PackedByteArray, key: PackedByteArray) → PackedByteArray`

用 HMAC-SHA256 为字节码包签名。

### eval_bytecode {#method-11}

`eval_bytecode(bytecode: PackedByteArray, options: JSBytecodeOptions = null) → Variant`

按验证选项执行普通脚本字节码。模块字节码通过导入加载。

### set_global {#method-12}

`set_global(name: StringName, value: Variant) → bool`

转换值并写入指定全局属性，返回写入是否成功。

### get_global {#method-13}

`get_global(name: StringName) → Variant`

读取并转换全局属性。可用 `has_global()` 区分缺失属性与空值。

### has_global {#method-14}

`has_global(name: StringName) → bool`

检查全局对象能否查找到该属性。

### delete_global {#method-15}

`delete_global(name: StringName) → bool`

删除指定全局属性。

### register_module {#method-16}

`register_module(module_name: String, exports: Dictionary) → Error`

将字典登记为指定模块的导出值。

### register_module_source {#method-17}

`register_module_source(module_name: String, source_code: String) → Error`

登记指定模块的 ES 源码。

### register_module_bytecode {#method-18}

`register_module_bytecode(module_name: String, bytecode: PackedByteArray, options: JSBytecodeOptions = null) → Error`

登记模块字节码和验证选项，导入时执行验证。

### unregister_module {#method-19}

`unregister_module(module_name: String) → bool`

移除模块登记。已实例化模块随当前上下文存续。

### has_registered_module {#method-20}

`has_registered_module(module_name: String) → bool`

查询该名称是否已登记。

### register_builtin_types {#method-21}

`register_builtin_types(type_names: PackedStringArray) → Error`

在 JS 全局对象安装指定数学构造器。

### register_all_builtin_types {#method-22}

`register_all_builtin_types() → void`

安装所有受支持的数学构造器。

### expose_script_class {#method-23}

`expose_script_class(js_class_name: StringName, script: Script) → Error`

将继承自 `RefCounted` 的 Godot 脚本公开为 JS 构造器。

### define_class {#method-24}

`define_class(js_class_name: StringName, register_as_global: bool = true) → JSClassBuilder`

创建自定义 JS 类的构建器。

### set_excluded_members {#method-25}

`set_excluded_members(members: PackedStringArray) → void`

替换 Godot 对象禁用键。读取禁用键返回 `undefined`，写入抛出 `TypeError`。已保存的方法也在调用时检查该键。
