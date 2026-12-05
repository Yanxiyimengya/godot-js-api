# Godot JavaScript Runtime

<div align="center">

<img src="docs/public/assets/logo.svg" width="240" alt="Godot JavaScript Runtime" />

**A QuickJS-based GDExtension for running JavaScript in Godot**

**English** | [简体中文](READMES/README.md)

[Documentation](https://yanxiyimengya.github.io/godot-js-api/en/) · [Quick Start](https://yanxiyimengya.github.io/godot-js-api/en/guide/quick-start.html) · [API Reference](https://yanxiyimengya.github.io/godot-js-api/en/reference/)

</div>

Run JavaScript from GDScript with `JSContext`, or use `JSRuntime` to manage multiple contexts, schedule asynchronous work, and inspect execution and memory usage. Scripts can receive Godot objects, call their methods, read and write properties, and use signals.

## Quick start

1. Copy the [`godot_js_runtime` add-on](example/addons/godot_js_runtime/) with the native library for your platform into your project's `addons/` directory.
2. Open the project in Godot and add this script to a node.

```gdscript
extends Node

func _ready() -> void:
    var ctx := JSContext.new()
    ctx.set_global("count", 6)
    var result = ctx.eval("count * 7", "example.js")
    if result is JSError:
        push_error(result.format())
    else:
        print(result) # 42
    ctx.dispose()
```

You can also open [the example project](example/project.godot) after placing the platform library in the add-on's `bin/` directory.

## Runtime features

| Task | API |
| --- | --- |
| Run scripts and ES modules | `JSContext.eval()`, `eval_module()`, `eval_file()` |
| Expose Godot objects and functions | `JSContext.set_global()` |
| Call JavaScript from GDScript | `JSFunction.invoke()`, `JSFunction.to_callable()` |
| Enable optional APIs per context | `CAP_CONSOLE`, `CAP_TIMERS`, `CAP_GODOT`, `CAP_OS` |
| Control asynchronous work | `JSRuntime.poll()`, `step()`, `pause()`, `resume()` |
| Inspect execution and memory | `JSRuntime.get_execution_stats()`, `get_memory_usage()` |

Enable `CAP_GODOT` to use constructors such as `new Godot.Node2D()`. Enable `CAP_OS` for contexts that need to import QuickJS's `os` module. Its system calls use the Godot process's permissions.

## Platform targets

The [GDExtension manifest](example/addons/godot_js_runtime/godot_js_runtime.gdextension) declares Godot 4.3 as the minimum version and lists Debug and Release libraries for these targets.

| Platform | Architectures or package |
| --- | --- |
| Windows | x86_64, ARM64 |
| Linux | x86_64, ARM64 |
| Android | x86_64, arm64-v8a |
| macOS | Universal framework |
| iOS | XCFramework, packaged separately with Xcode |

## Build from source

Use CMake 3.24 or later and a C++20 compiler. Before configuring, make sure the project dependency checkouts are present at `thirdparty/godot-cpp` and `thirdparty/quickjs-ng`. CMake uses these checkouts to build the extension.

On Windows x64 with Visual Studio 2022, run these commands from the repository root.

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug --parallel
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release --parallel
```

Build output goes to [the example add-on](example/addons/godot_js_runtime/) under `bin/<platform>/`. See the [build workflow](.github/workflows/build.yml) for Linux, macOS, and Android configuration commands.
