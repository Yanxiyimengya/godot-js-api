# 快速开始

## 安装

如果你仅仅是使用插件，那么你便可以在 Github Release 中直接下载插件的二进制构建版本使用。

解压插件压缩包，确保插件的 `addons/godot_js_api` 目录被放到 Godot 项目中同样的的 `addons/godot_js_api`目录。


## 执行第一段 JavaScript

下面的代码以最直观的方式展示了如何创建一个 JavaScript 上下文，并在上下文环境中设置变量值 `count` 为 6，返回 `count * 7` 的结果。

如果 JavaScript 代码执行出错，插件将返回 `JSError`，你可以通过 `JSError` 获取错误详情。

```gdscript
var ctx : JSContext = JSContext.new()
ctx.set_global("count", 6)
var result := ctx.eval("count * 7", "example.js")
if result is JSError:
    push_error(result.format())
else:
    print(result) # 42
ctx.dispose()
```

## 加载 ES 模块

下面的代码展示如何在 GDScript 中按照两种不同的方式（原生 GDScript 字典 / JavaScript）定义一个可被加载的 ES 模块，并注册给 JavaScript 上下文使用：

```gdscript
var ctx : JSContext = JSContext.new()
ctx.register_module("game:config", {"base": 21})
var result = ctx.eval_module("""
    import { base } from "game:config";
    export const score = base * 2;
""", "game:example")
if result is JSObject:
    print(result.get_property("score")) # 42
elif result is JSError:
    push_error(result.format())
ctx.dispose()
```

## 运行定时器与 Promise

下面的代码执行一个返回 JavaScript Promise 的字符串。
JavaScript 程序约 50 毫秒后完成，并返回数值 42，最后由 Godot 获取异步返回结果。

```gdscript
extends Node

var runtime := JSRuntime.new()
var ctx: JSContext

func _ready() -> void:
    runtime.auto_drain_jobs = false
    ctx = runtime.create_context(JSRuntime.CAP_DEFAULT | JSRuntime.CAP_TIMERS)
    var result = ctx.eval("new Promise(resolve => setTimeout(() => resolve(42), 50))")
    if result is JSPromise:
        if result.get_state() == JSPromise.PENDING:
            await result.settled
        print(result.get_result())
    elif result is JSError:
        push_error(result.format())

func _process(delta: float) -> void:
    runtime.poll(delta, 64, 64, 2000)

func _exit_tree() -> void:
    runtime.dispose()
```