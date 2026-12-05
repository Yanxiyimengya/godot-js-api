# Quick Start

## Installation

If you only want to use the plugin, download the prebuilt binary release directly from GitHub Releases.

Extract the archive and ensure the `addons/godot_js_api` (or `addons/godot_js_runtime`) directory is placed inside your Godot project's `addons/` directory.

## Running Your First JavaScript Snippet

The example below creates a JavaScript context, sets a global variable `count` to `6`, and evaluates `count * 7`.

If JavaScript execution fails, the plugin returns a `JSError` containing the error details.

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

## Loading ES Modules

The example below registers a native GDScript `Dictionary` as a synthetic ES module and imports it from JavaScript:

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

## Running Timers and Promises

The example below evaluates code that returns a JavaScript `Promise`. After roughly 50 ms, the Promise resolves to `42` and GDScript receives the result asynchronously.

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
