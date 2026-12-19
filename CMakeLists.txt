cmake_minimum_required(VERSION 3.24)

project(godot_js_runtime VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Ensure position-independent code for all static dependencies linked into shared library
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Include QuickJS native modules for host-controlled registration
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(QJS_BUILD_LIBC ON CACHE BOOL "" FORCE)
set(QJS_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(QJS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

add_subdirectory(thirdparty/quickjs-ng EXCLUDE_FROM_ALL)
add_subdirectory(thirdparty/godot-cpp EXCLUDE_FROM_ALL)

set(GDJS_SOURCES
    src/register_types.cpp
    src/core/js_error.cpp
    src/core/handle_registry.cpp
    src/core/execution_scope.cpp
    src/core/js_runtime.cpp
    src/core/js_context.cpp
    src/host/timers.cpp
    src/host/console.cpp
    src/interop/callable_bridge.cpp
    src/values/packed_arrays.cpp
    src/invoke/js_invoker.cpp
    src/interop/object_bindings.cpp
    src/interop/object_wrapper.cpp
    src/interop/native_value.cpp
    src/interop/marshaller.cpp
    src/interop/js_class_builder.cpp
    src/proxies/js_object.cpp
    src/proxies/js_function.cpp
    src/proxies/js_promise.cpp
    src/modules/js_module_loader.cpp
    src/modules/synthetic_module.cpp
    src/builtins/builtin_types.cpp
    src/builtins/builtin_types_ext.cpp
    src/resource/js_script_resource.cpp
    src/resource/js_resource_format.cpp
)

add_library(godot_js_runtime SHARED ${GDJS_SOURCES})

target_include_directories(godot_js_runtime PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(godot_js_runtime PRIVATE
    godot::cpp
    qjs
)

# Match Godot's no-exceptions / no-RTTI convention where appropriate
if(MSVC)
    target_compile_options(godot_js_runtime PRIVATE /W3 /wd4244 /wd4267 /wd4996 /utf-8)
    target_compile_definitions(godot_js_runtime PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
    target_compile_options(godot_js_runtime PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

set(GDJS_OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/example/addons/godot_js_runtime/bin" CACHE PATH "Plugin binary output directory")

# Output naming matching .gdextension convention
set(GDJS_PLATFORM_NAME "unknown")
set(GDJS_ARCH_NAME "x86_64")
if(WIN32)
    set(GDJS_PLATFORM_NAME "windows")
    if(CMAKE_GENERATOR_PLATFORM MATCHES "ARM64" OR CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64")
        set(GDJS_ARCH_NAME "arm64")
    endif()
elseif(APPLE)
    if(IOS)
        set(GDJS_PLATFORM_NAME "ios")
        if(CMAKE_OSX_SYSROOT MATCHES "iphonesimulator" OR CMAKE_OSX_ARCHITECTURES MATCHES "x86_64")
            set(GDJS_ARCH_NAME "universal.simulator")
        else()
            set(GDJS_ARCH_NAME "arm64")
        endif()
    else()
        set(GDJS_PLATFORM_NAME "macos")
        set(GDJS_ARCH_NAME "universal")
    endif()
elseif(ANDROID)
    set(GDJS_PLATFORM_NAME "android")
    if(ANDROID_ABI STREQUAL "arm64-v8a")
        set(GDJS_ARCH_NAME "arm64")
    else()
        set(GDJS_ARCH_NAME "${ANDROID_ABI}")
    endif()
elseif(UNIX)
    set(GDJS_PLATFORM_NAME "linux")
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
        set(GDJS_ARCH_NAME "arm64")
    endif()
endif()

set(GDJS_TARGET_TYPE "template_debug")
if(CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
    set(GDJS_TARGET_TYPE "template_release")
endif()

set_target_properties(godot_js_runtime PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "godot_js_runtime.${GDJS_PLATFORM_NAME}.${GDJS_TARGET_TYPE}.${GDJS_ARCH_NAME}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${GDJS_OUTPUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${GDJS_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY_DEBUG "${GDJS_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY_RELEASE "${GDJS_OUTPUT_DIR}"
)

if(APPLE)
    set_target_properties(godot_js_runtime PROPERTIES
        MACOSX_RPATH ON
        INSTALL_NAME_DIR "@rpath"
        BUILD_WITH_INSTALL_NAME_DIR ON
    )
endif()
