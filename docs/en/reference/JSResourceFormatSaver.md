# JSResourceFormatSaver

Inherits: `ResourceFormatSaver`

Godot resource saver for JavaScript files.

## Description

Automatically registered during extension initialization. Applications use `ResourceSaver.save()` to write a [JSScriptResource](./JSScriptResource.md) to a `.js` or `.mjs` file.

## Methods

| Return Type | Method |
| --- | --- |
| `PackedStringArray` | [`_get_recognized_extensions(resource: Resource)`](#method-0) |
| `bool` | [`_recognize(resource: Resource)`](#method-1) |
| `Error` | [`_save(resource: Resource, path: String, flags: int)`](#method-2) |

## Method Descriptions

### _get_recognized_extensions {#method-0}

`_get_recognized_extensions(resource: Resource) → PackedStringArray`

Returns the supported save extensions for the specified resource.

### _recognize {#method-1}

`_recognize(resource: Resource) → bool`

Checks whether this saver supports the given resource.

### _save {#method-2}

`_save(resource: Resource, path: String, flags: int) → Error`

Called by Godot's resource system. Writes the script resource's `source_code` to the target path and returns the result.
