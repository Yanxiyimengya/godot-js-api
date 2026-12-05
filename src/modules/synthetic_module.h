#pragma once

#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <quickjs.h>

#include "modules/js_module_loader.h"

namespace gdjs {

class JSContextImpl;
class JSRuntimeImpl;
struct RuntimeClassIDs;

struct RegisteredModuleEntry {
    enum class Kind {
        SYNTHETIC_DICT,
        SOURCE,
        BYTECODE,
    };

    Kind kind = Kind::SOURCE;
    godot::Dictionary exports;
    godot::String source_code;
    godot::PackedByteArray bytecode;
    godot::Ref<godot::JSBytecodeOptions> bytecode_options;
};

// Registers private-value carrier class and module loader callbacks on JSRuntime.
void register_module_system_on_runtime(::JSRuntime *raw_rt, JSRuntimeImpl *rt_impl, const RuntimeClassIDs &ids);

// Creates a synthetic ES Module from a Godot Dictionary using JS_SetModulePrivateValue.
JSModuleDef *create_synthetic_module(
    JSContextImpl *ctx_impl,
    const godot::String &module_name,
    const godot::Dictionary &exports);

// Compiles script or module to a versioned bytecode package.
godot::Variant compile_to_bytecode_package(
    JSContextImpl *ctx_impl,
    const godot::String &code,
    const godot::String &name,
    bool as_module);

// Signs an unsigned bytecode package with HMAC-SHA256 using `key`.
godot::PackedByteArray sign_bytecode_package(
    const godot::PackedByteArray &pkg,
    const godot::PackedByteArray &key);

// Validates package header (magic, format version, QuickJS ABI, signature policy) and loads bytecode.
JSValue load_bytecode_package(
    JSContextImpl *ctx_impl,
    const godot::PackedByteArray &pkg,
    const godot::Ref<godot::JSBytecodeOptions> &options,
    bool expect_module);

} // namespace gdjs
