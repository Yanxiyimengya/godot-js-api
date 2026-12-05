# JSScriptResource

继承自 `Resource`

保存 JavaScript 源码的 Godot 资源。

## 描述

用于加载或保存 `.js` 和 `.mjs` 文件。将源码和资源路径交给上下文，可以用资源路径作为模块标识。

## 属性

| 类型 | 属性 | 默认值 |
| --- | --- | --- |
| `String` | [`source_code`](#property-0) | `""` |

## 属性说明

### source_code {#property-0}

`source_code: String`

源文件文本。

## 示例

```gdscript
var source := load("res://scripts/main.mjs") as JSScriptResource
if source != null:
    var result = ctx.eval_module(source.source_code, source.resource_path)
```
