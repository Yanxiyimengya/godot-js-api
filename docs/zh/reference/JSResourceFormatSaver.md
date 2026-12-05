# JSResourceFormatSaver

继承自 `ResourceFormatSaver`

Godot 的 JavaScript 资源保存器。

## 描述

扩展初始化时自动注册。应用通过 `ResourceSaver.save()` 将 [JSScriptResource](./JSScriptResource.md) 写入 `.js` 或 `.mjs` 文件。

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `PackedStringArray` | [`_get_recognized_extensions(resource: Resource)`](#method-0) |
| `bool` | [`_recognize(resource: Resource)`](#method-1) |
| `Error` | [`_save(resource: Resource, path: String, flags: int)`](#method-2) |

## 方法说明

### _get_recognized_extensions {#method-0}

`_get_recognized_extensions(resource: Resource) → PackedStringArray`

返回指定资源支持的保存扩展名。

### _recognize {#method-1}

`_recognize(resource: Resource) → bool`

检查此保存器是否支持该资源。

### _save {#method-2}

`_save(resource: Resource, path: String, flags: int) → Error`

由 Godot 的资源系统调用。将脚本资源的 `source_code` 写入目标路径并返回结果。
