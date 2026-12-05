# Godot JavaScript Runtime

<div align="center">

<img src="../docs/public/assets/logo.svg" width="400" alt="GodotJavaScriptRuntime" />

**由宿主配置的 Godot JavaScript 运行时**

[English](../README.md) | **简体中文**

[![GitHub Stars](https://img.shields.io/github/stars/Yanxiyimengya/godot-js-api?style=flat&logo=github&label=Stars)](https://github.com/Yanxiyimengya/godot-js-api/stargazers)
[![Bilibili](https://img.shields.io/badge/Bilibili-烟汐忆梦_YM-FF8800.svg?style=flat-square)](https://space.bilibili.com/481430814)

</div>

本插件允许你在 Godot 中运行现代 **JavaScript** 代码，支持桌面和移动平台。

你可以向 JavaScript 上下文暴露 API 接口，允许 JavaScript 访问 Godot 原生类型或者你自定义的类或函数；你也可以从 GDScript 访问、读写和调用 JavaScript 上下文的变量、对象、函数与异步 Promise。

想了解更多信息，请查看 [在线文档](https://yanxiyimengya.github.io/godot-js-api/)

---

## 特点

- 从字符串、文件或模块运行 JavaScript 代码
- 自由控制 JavaScript 上下文与虚拟机
- 宿主按上下文配置 Godot 与系统模块
- 支持 Godot 原生内置数学类型
- GDScript 与 JS 双向互通
- 向 JS 提交自定义类型
- 灵活的模块系统与自定义加载器
- 错误处理与生命周期安全

## 支持平台与版本

- **Godot 版本**：**Godot 4.3+**
- **目标平台**：
    - Windows (`x86_64` / `arm64`)
    - Linux (`x86_64` / `arm64`)
    - macOS (`universal` `.framework`)
    - Android (`arm64-v8a` / `x86_64`)
    - iOS (`xcframework`)

## 从源码构建

### 环境要求

- **CMake** >= 3.24
- **对应平台的 C++20 编译器**

### 克隆仓库

在 git 输入:

```bash
git clone https://github.com/Yanxiyimengya/godot-js-api.git
```

配置 CMake 前，确认项目所用的依赖源码已放在 `thirdparty/godot-cpp` 和 `thirdparty/quickjs-ng`。


### Windows 构建

```bash
git clone https://github.com/Yanxiyimengya/godot-js-api.git
cd godot-js-api

cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release --parallel
```

### Linux 构建

```bash
cmake -S . -B build/linux-release -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/linux-release --parallel
```

### macOS 构建

```bash
cmake -S . -B build/macos-release \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/macos-release --parallel
```

### Android 交叉编译

```bash
# arm64-v8a
cmake -S . -B build/android-arm64 \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/android-arm64 --parallel

# x86_64
cmake -S . -B build/android-x86_64 \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=x86_64 \
  -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/android-x86_64 --parallel
```

### iOS 构建

```bash
# arm64
cmake -S . -B build/ios-device -G Xcode \
  -DCMAKE_SYSTEM_NAME=iOS \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/ios-device --config Release

# arm64 + x86_64
cmake -S . -B build/ios-sim -G Xcode \
  -DCMAKE_SYSTEM_NAME=iOS \
  -DCMAKE_OSX_SYSROOT=iphonesimulator \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/ios-sim --config Release

# 合并为 .xcframework
xcodebuild -create-xcframework \
  -library <ios-device-产物路径> \
  -library <ios-sim-产物路径> \
  -output example/addons/godot_js_runtime/bin/ios/libgodot_js_runtime.ios.template_release.xcframework
```
