# JSScriptResource

Inherits: `Resource`

Godot resource that stores JavaScript source code.

## Description

Used to load or save `.js` and `.mjs` files. Pass its source code and resource path to a context to use the resource path as the module identifier.

## Properties

| Type | Property | Default |
| --- | --- | --- |
| `String` | [`source_code`](#property-0) | `""` |

## Property Descriptions

### source_code {#property-0}

`source_code: String`

Source file text.

## Example

```gdscript
var source := load("res://scripts/main.mjs") as JSScriptResource
if source != null:
    var result = ctx.eval_module(source.source_code, source.resource_path)
```
