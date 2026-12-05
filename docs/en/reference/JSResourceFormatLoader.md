# JSResourceFormatLoader

Inherits: `ResourceFormatLoader`

Godot resource loader for JavaScript files.

## Description

Automatically registered during extension initialization. Applications can load `.js` or `.mjs` files via `ResourceLoader.load()`, `load()`, or `preload()` to obtain a [JSScriptResource](./JSScriptResource.md).

## Methods

| Return Type | Method |
| --- | --- |
| `PackedStringArray` | [`_get_recognized_extensions()`](#method-0) |
| `bool` | [`_handles_type(type: StringName)`](#method-1) |
| `String` | [`_get_resource_type(path: String)`](#method-2) |
| `Variant` | [`_load(path: String, original_path: String, use_sub_threads: bool, cache_mode: int)`](#method-3) |

## Method Descriptions

### _get_recognized_extensions {#method-0}

`_get_recognized_extensions() → PackedStringArray`

Returns the recognized extensions `js` and `mjs`.

### _handles_type {#method-1}

`_handles_type(type: StringName) → bool`

Checks whether the specified resource type is handled by this loader.

### _get_resource_type {#method-2}

`_get_resource_type(path: String) → String`

Returns the resource type based on the path extension.

### _load {#method-3}

`_load(path: String, original_path: String, use_sub_threads: bool, cache_mode: int) → Variant`

Called by Godot's resource system. Opens the script file and returns the source resource or a Godot error code.
