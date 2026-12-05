# JSMemoryModuleLoader

Inherits: [JSModuleLoader](./JSModuleLoader.md)

Stores source or bytecode modules in memory.

## Description

After registering modules by name, assign the loader to `runtime.module_loader`. Already instantiated modules remain alive for the lifetime of their owning context.

## Methods

| Return Type | Method |
| --- | --- |
| `void` | [`put_source(name: String, code: String)`](#method-0) |
| `void` | [`put_bytecode(name: String, bytes: PackedByteArray)`](#method-1) |
| `bool` | [`has_module(name: String)`](#method-2) |
| `bool` | [`remove_module(name: String)`](#method-3) |
| `void` | [`clear()`](#method-4) |

## Method Descriptions

### put_source {#method-0}

`put_source(name: String, code: String) → void`

Registers or replaces module source code by name.

### put_bytecode {#method-1}

`put_bytecode(name: String, bytes: PackedByteArray) → void`

Registers module bytecode. Verification runs when imported.

### has_module {#method-2}

`has_module(name: String) → bool`

Checks whether a module with the given name is registered in memory.

### remove_module {#method-3}

`remove_module(name: String) → bool`

Removes the registration with the specified name, returning whether removal succeeded.

### clear {#method-4}

`clear() → void`

Clears all registered modules.

## Example

```gdscript
var loader := JSMemoryModuleLoader.new()
loader.put_source("entry.mjs", "export const score = 42;")
runtime.module_loader = loader
var result = ctx.eval_file("entry.mjs")
```
