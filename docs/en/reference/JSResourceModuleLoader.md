# JSResourceModuleLoader

Inherits: [JSModuleLoader](./JSModuleLoader.md)

Loads JavaScript modules from Godot resource directories.

## Description

Relative imports are resolved against the importing module's location. Resolved paths must remain within `root_prefix` and have an allowed extension. Module methods are inherited from [JSModuleLoader](./JSModuleLoader.md).

## Properties

| Type | Property | Default |
| --- | --- | --- |
| `String` | [`root_prefix`](#property-0) | `"res://"` |
| `PackedStringArray` | [`allowed_extensions`](#property-1) | `[".js", ".mjs"]` |
| `bool` | [`allow_bytecode`](#property-2) | `false` |

## Property Descriptions

### root_prefix {#property-0}

`root_prefix: String`

| | Method |
| --- | --- |
| Setter | `set_root_prefix()` |
| Getter | `get_root_prefix()` |

Specifies the root resource directory allowed for resolution and loading.

### allowed_extensions {#property-1}

`allowed_extensions: PackedStringArray`

| | Method |
| --- | --- |
| Setter | `set_allowed_extensions()` |
| Getter | `get_allowed_extensions()` |

Specifies the file extensions allowed for loading.

### allow_bytecode {#property-2}

`allow_bytecode: bool`

| | Method |
| --- | --- |
| Setter | `set_allow_bytecode()` |
| Getter | `get_allow_bytecode()` |

Allows loading module bytecode from resources that match the path and extension rules.

## Example

```gdscript
runtime.module_loader = JSResourceModuleLoader.new()
var result = ctx.eval_file("main.mjs")
```
