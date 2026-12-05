# JSResourceFormatLoader

继承自 `ResourceFormatLoader`

Godot 的 JavaScript 资源加载器。

## 描述

扩展初始化时自动注册。应用可以用 `ResourceLoader.load()`、`load()` 或 `preload()` 读取 `.js` 或 `.mjs`，得到 [JSScriptResource](./JSScriptResource.md)。

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `PackedStringArray` | [`_get_recognized_extensions()`](#method-0) |
| `bool` | [`_handles_type(type: StringName)`](#method-1) |
| `String` | [`_get_resource_type(path: String)`](#method-2) |
| `Variant` | [`_load(path: String, original_path: String, use_sub_threads: bool, cache_mode: int)`](#method-3) |

## 方法说明

### _get_recognized_extensions {#method-0}

`_get_recognized_extensions() → PackedStringArray`

返回加载器识别的扩展名 `js` 和 `mjs`。

### _handles_type {#method-1}

`_handles_type(type: StringName) → bool`

检查指定资源类型是否由此加载器处理。

### _get_resource_type {#method-2}

`_get_resource_type(path: String) → String`

根据路径扩展名返回资源类型。

### _load {#method-3}

`_load(path: String, original_path: String, use_sub_threads: bool, cache_mode: int) → Variant`

由 Godot 的资源系统调用。打开脚本文件，并返回源码资源或 Godot 错误码。
