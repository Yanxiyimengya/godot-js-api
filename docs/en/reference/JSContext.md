# JSContext

Inherits: `RefCounted`

Manages a set of JS globals, modules, and Godot object access rules.

## Description

Create an isolated context with `JSContext.new()`, or attach to a shared runtime via `JSRuntime.create_context()`. Evaluation results are returned according to the [Type Conversion](../guide/types.md) rules.

## Properties

| Type | Property | Default |
| --- | --- | --- |
| `bool` | [`int64_as_bigint`](#property-0) | `false` |

## Methods

| Return Type | Method |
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

## Signals

| Signature |
| --- |
| [`error_occurred(error: JSError)`](#signal-0) |

## Signal Descriptions

### error_occurred {#signal-0}

`error_occurred(error: JSError)`

Emitted when the context reports an evaluation, proxy invocation, or asynchronous execution error. Synchronous calls can also inspect the returned `JSError` directly.

## Property Descriptions

### int64_as_bigint {#property-0}

`int64_as_bigint: bool`

| | Method |
| --- | --- |
| Setter | `set_int64_as_bigint()` |
| Getter | `get_int64_as_bigint()` |

When enabled, Godot integers are passed into JS as `bigint`, preserving signed 64-bit integer precision.

## Method Descriptions

### static create_with_runtime {#method-0}

`static create_with_runtime(runtime: JSRuntime, capabilities: int = JSRuntime.CAP_DEFAULT) → JSContext`

Creates a context attached to an existing non-exclusive runtime.

### get_runtime {#method-1}

`get_runtime() → JSRuntime`

Returns the owning runtime.

### get_global_object {#method-2}

`get_global_object() → JSObject`

Returns an object proxy for `globalThis`.

### is_disposed {#method-3}

`is_disposed() → bool`

Checks whether disposal has been requested for the context.

### dispose {#method-4}

`dispose() → void`

Frees the context and invalidates all proxies owned by it.

### eval {#method-5}

`eval(code: String, filename: String = "<eval>") → Variant`

Evaluates a classic script. The filename is used for error locations; returns a `JSError` on failure.

### eval_module {#method-6}

`eval_module(code: String, module_name: String) → Variant`

Evaluates an ES module. Returns the module namespace, a pending `JSPromise`, or a `JSError`.

### eval_file {#method-7}

`eval_file(path: String, as_module: bool = true) → Variant`

Loads the entry file through the runtime's module loader and evaluates it as a module or classic script.

### compile_script {#method-8}

`compile_script(code: String, filename: String = "<script>") → Variant`

Compiles a classic script, returning a `PackedByteArray` or a `JSError`.

### compile_module {#method-9}

`compile_module(code: String, module_name: String) → Variant`

Compiles a bytecode bundle usable by a module loader.

### sign_bytecode {#method-10}

`sign_bytecode(bytecode: PackedByteArray, key: PackedByteArray) → PackedByteArray`

Signs a bytecode bundle using HMAC-SHA256.

### eval_bytecode {#method-11}

`eval_bytecode(bytecode: PackedByteArray, options: JSBytecodeOptions = null) → Variant`

Evaluates classic script bytecode with the given verification options. Module bytecode is loaded via imports.

### set_global {#method-12}

`set_global(name: StringName, value: Variant) → bool`

Converts the value and writes it to the specified global property, returning whether the write succeeded.

### get_global {#method-13}

`get_global(name: StringName) → Variant`

Reads and converts a global property. Use `has_global()` to distinguish missing properties from `null` values.

### has_global {#method-14}

`has_global(name: StringName) → bool`

Checks whether the property can be found on the global object.

### delete_global {#method-15}

`delete_global(name: StringName) → bool`

Deletes the specified global property.

### register_module {#method-16}

`register_module(module_name: String, exports: Dictionary) → Error`

Registers a dictionary as the exports of the specified module.

### register_module_source {#method-17}

`register_module_source(module_name: String, source_code: String) → Error`

Registers ES module source code for the specified module name.

### register_module_bytecode {#method-18}

`register_module_bytecode(module_name: String, bytecode: PackedByteArray, options: JSBytecodeOptions = null) → Error`

Registers module bytecode and verification options; verification runs when imported.

### unregister_module {#method-19}

`unregister_module(module_name: String) → bool`

Unregisters a module. Already instantiated modules remain alive for the lifetime of the current context.

### has_registered_module {#method-20}

`has_registered_module(module_name: String) → bool`

Checks whether a module with the given name is registered.

### register_builtin_types {#method-21}

`register_builtin_types(type_names: PackedStringArray) → Error`

Installs the specified math constructors on the JS global object.

### register_all_builtin_types {#method-22}

`register_all_builtin_types() → void`

Installs all supported math constructors.

### expose_script_class {#method-23}

`expose_script_class(js_class_name: StringName, script: Script) → Error`

Exposes a Godot `Script` inheriting from `RefCounted` as a JS constructor.

### define_class {#method-24}

`define_class(js_class_name: StringName, register_as_global: bool = true) → JSClassBuilder`

Creates a builder for defining a custom JS class.

### set_excluded_members {#method-25}

`set_excluded_members(members: PackedStringArray) → void`

Replaces the excluded member keys for Godot objects. Reading an excluded key returns `undefined`, and writing throws `TypeError`. Saved methods also check this key upon invocation.
