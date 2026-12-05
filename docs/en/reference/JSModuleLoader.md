# JSModuleLoader

Inherits: `RefCounted`

Base class for JavaScript module loaders.

## Description

Module loading first resolves the specifier, then loads the module. GDScript subclasses can override the two virtual methods. Avoid re-entering evaluation APIs on the same context inside loader callbacks.

## Properties

| Type | Property | Default |
| --- | --- | --- |
| `JSBytecodeOptions` | [`bytecode_options`](#property-0) | `null` |

## Methods

| Return Type | Method |
| --- | --- |
| `String` | [`resolve_specifier(base_name: String, specifier: String)`](#method-0) |
| `String` | [`_resolve_specifier(base_name: String, specifier: String)`](#method-1) (virtual) |
| `Variant` | [`load_module(module_name: String)`](#method-2) |
| `Variant` | [`_load_module(module_name: String)`](#method-3) (virtual) |

## Property Descriptions

### bytecode_options {#property-0}

`bytecode_options: JSBytecodeOptions`

| | Method |
| --- | --- |
| Setter | `set_bytecode_options()` |
| Getter | `get_bytecode_options()` |

Specifies verification options for bytecode returned by this loader.

## Method Descriptions

### resolve_specifier {#method-0}

`resolve_specifier(base_name: String, specifier: String) → String`

Normalizes an import specifier into a canonical module identifier. An empty string indicates that the specifier could not be resolved.

### _resolve_specifier {#method-1}

`_resolve_specifier(base_name: String, specifier: String) → String (virtual)`

Implements custom specifier resolution. `base_name` is the module initiating the import.

### load_module {#method-2}

`load_module(module_name: String) → Variant`

Loads the resolved module. The result can be source code, an exports dictionary, bytecode, or a `JSError`.

### _load_module {#method-3}

`_load_module(module_name: String) → Variant (virtual)`

Loads the module for the given identifier and returns content for the runtime to load.
