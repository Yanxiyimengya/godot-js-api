# JSResourceModuleLoader

继承自 [JSModuleLoader](./JSModuleLoader.md)

从 Godot 资源目录读取 JavaScript 模块。

## 描述

相对导入以当前模块位置为基准。解析出的路径须位于 `root_prefix` 内，并具有允许的扩展名。模块方法继承自 [JSModuleLoader](./JSModuleLoader.md)。

## 属性

| 类型 | 属性 | 默认值 |
| --- | --- | --- |
| `String` | [`root_prefix`](#property-0) | `"res://"` |
| `PackedStringArray` | [`allowed_extensions`](#property-1) | `[".js", ".mjs"]` |
| `bool` | [`allow_bytecode`](#property-2) | `false` |

## 属性说明

### root_prefix {#property-0}

`root_prefix: String`

| | 方法 |
| --- | --- |
| 设置 | `set_root_prefix()` |
| 读取 | `get_root_prefix()` |

指定允许解析和加载的资源根目录。

### allowed_extensions {#property-1}

`allowed_extensions: PackedStringArray`

| | 方法 |
| --- | --- |
| 设置 | `set_allowed_extensions()` |
| 读取 | `get_allowed_extensions()` |

指定允许加载的文件扩展名。

### allow_bytecode {#property-2}

`allow_bytecode: bool`

| | 方法 |
| --- | --- |
| 设置 | `set_allow_bytecode()` |
| 读取 | `get_allow_bytecode()` |

允许从符合路径及扩展名规则的资源读取模块字节码。

## 示例

```gdscript
runtime.module_loader = JSResourceModuleLoader.new()
var result = ctx.eval_file("main.mjs")
```
