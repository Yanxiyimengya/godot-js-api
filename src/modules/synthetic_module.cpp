#include <quickjs-libc.h>
#include "modules/module_registry.h"

#include "modules/synthetic_module.h"

#include <cstring>
#include <vector>

#include <godot_cpp/classes/crypto.hpp>
#include <godot_cpp/classes/hashing_context.hpp>
#include <godot_cpp/variant/array.hpp>

#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/marshaller.h"

namespace gdjs {

namespace {

constexpr uint8_t kBytecodeMagic[4] = {'G', 'D', 'J', 'S'};
constexpr uint16_t kBytecodeFormatVersion = 1;
constexpr uint16_t kPluginAbiVersion = 1;
constexpr uint32_t kQuickJsVersionTag = 0x00010000; // bump whenever quickjs-ng submodule upgrades

struct SyntheticPrivateOpaque {
    godot::Dictionary exports;
};

void synthetic_private_finalizer(::JSRuntime *rt, JSValue val) {
    auto *rt_impl = static_cast<JSRuntimeImpl *>(JS_GetRuntimeOpaque(rt));
    if (!rt_impl) {
        return;
    }
    auto *opaque = static_cast<SyntheticPrivateOpaque *>(JS_GetOpaque(val, rt_impl->class_ids().synthetic_module_private));
    if (!opaque) {
        return;
    }
    rt_impl->deferred_queue().enqueue_variant(godot::Variant(opaque->exports));
    opaque->~SyntheticPrivateOpaque();
    js_free_rt(rt, opaque);
}

int gdjs_synthetic_module_init(::JSContext *ctx, JSModuleDef *m) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return -1;
    }

    JSValue priv = JS_GetModulePrivateValue(ctx, m);
    auto *rt_impl = ctx_impl->runtime_impl().get();
    auto *opaque = static_cast<SyntheticPrivateOpaque *>(JS_GetOpaque(priv, rt_impl->class_ids().synthetic_module_private));
    if (!opaque) {
        JS_FreeValue(ctx, priv);
        return -1;
    }

    godot::Array keys = opaque->exports.keys();
    bool has_default = false;
    JSValue default_obj = JS_NewObject(ctx);

    for (int64_t i = 0; i < keys.size(); ++i) {
        godot::String k = keys[i];
        if (k == "default") {
            has_default = true;
        }
        godot::CharString k_utf8 = k.utf8();
        JSValue js_val = Marshaller::variant_to_js(ctx_impl, opaque->exports[keys[i]]);
        if (JS_IsException(js_val)) {
            JS_FreeValue(ctx, default_obj);
            JS_FreeValue(ctx, priv);
            return -1;
        }
        JS_SetPropertyStr(ctx, default_obj, k_utf8.get_data(), JS_DupValue(ctx, js_val));
        if (JS_SetModuleExport(ctx, m, k_utf8.get_data(), js_val) < 0) {
            JS_FreeValue(ctx, default_obj);
            JS_FreeValue(ctx, priv);
            return -1;
        }
    }

    if (!has_default) {
        if (JS_SetModuleExport(ctx, m, "default", default_obj) < 0) {
            JS_FreeValue(ctx, priv);
            return -1;
        }
    } else {
        JS_FreeValue(ctx, default_obj);
    }

    JS_FreeValue(ctx, priv);
    return 0;
}

godot::String normalize_relative_path(const godot::String &base_name, const godot::String &specifier) {
    if (!specifier.begins_with("./") && !specifier.begins_with("../")) {
        return specifier;
    }
    godot::String dir = base_name.get_base_dir();
    godot::String joined = dir.is_empty() ? specifier : dir.path_join(specifier);
    godot::String simplified = joined.simplify_path();
    // Reject path traversal escaping root.
    if (simplified.begins_with("..") || simplified.contains("/../")) {
        return godot::String();
    }
    return simplified;
}

char *gdjs_module_normalize(::JSContext *ctx, const char *base_name, const char *name, void * /*opaque*/) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return nullptr;
    }

    godot::String spec = godot::String::utf8(name ? name : "");
    godot::String base = godot::String::utf8(base_name ? base_name : "");

    // 1. Registered module in current context -> exact match bypasses loader normalization.
    if (spec == "os" || ctx_impl->modules().contains(spec)) {
        godot::CharString utf8 = spec.utf8();
        char *res = static_cast<char *>(js_malloc(ctx, static_cast<size_t>(utf8.length()) + 1));
        if (res) {
            std::memcpy(res, utf8.get_data(), static_cast<size_t>(utf8.length()) + 1);
        }
        return res;
    }

    // 2. Delegate to runtime.module_loader if present.
    godot::String resolved;
    auto loader_ref = ctx_impl->runtime_impl()->get_module_loader();
    auto *loader = godot::Object::cast_to<godot::JSModuleLoader>(loader_ref.ptr());
    if (loader) {
        ModuleRegistry::LoaderScope scope(ctx_impl->modules());
        resolved = loader->resolve_specifier(base, spec);
    } else {
        resolved = normalize_relative_path(base, spec);
    }

    if (resolved.is_empty()) {
        JS_ThrowReferenceError(ctx, "Module specifier '%s' rejected by normalizer", name ? name : "");
        return nullptr;
    }

    godot::CharString out_utf8 = resolved.utf8();
    char *res = static_cast<char *>(js_malloc(ctx, static_cast<size_t>(out_utf8.length()) + 1));
    if (res) {
        std::memcpy(res, out_utf8.get_data(), static_cast<size_t>(out_utf8.length()) + 1);
    }
    return res;
}

JSModuleDef *compile_source_to_module(::JSContext *ctx, const godot::String &module_name, const godot::String &source) {
    godot::CharString src_utf8 = source.utf8();
    godot::CharString name_utf8 = module_name.utf8();
    JSValue func_val = JS_Eval(ctx,
                               src_utf8.get_data(),
                               static_cast<size_t>(src_utf8.length()),
                               name_utf8.get_data(),
                               JS_EVAL_TYPE_MODULE | JS_EVAL_FLAG_COMPILE_ONLY);
    if (JS_IsException(func_val)) {
        return nullptr;
    }
    auto *m = static_cast<JSModuleDef *>(JS_VALUE_GET_PTR(func_val));
    JS_FreeValue(ctx, func_val);
    return m;
}

JSModuleDef *gdjs_module_loader(::JSContext *ctx, const char *module_name, void * /*opaque*/) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        JS_ThrowInternalError(ctx, "JSContext is disposed");
        return nullptr;
    }

    godot::String mod_name = godot::String::utf8(module_name ? module_name : "");

    if (mod_name == "os") {
        if (!ctx_impl->has_capability(godot::JSRuntime::CAP_OS)) {
            JS_ThrowReferenceError(ctx, "The os module requires CAP_OS");
            return nullptr;
        }
        return js_init_module_os(ctx, module_name);
    }

    // 1. Check context's registered virtual modules first.
    if (const auto *entry = ctx_impl->modules().find(mod_name)) {
        switch (entry->kind) {
            case RegisteredModuleEntry::Kind::SYNTHETIC_DICT:
                return create_synthetic_module(ctx_impl, mod_name, entry->exports);
            case RegisteredModuleEntry::Kind::SOURCE:
                return compile_source_to_module(ctx, mod_name, entry->source_code);
            case RegisteredModuleEntry::Kind::BYTECODE: {
                JSValue val = load_bytecode_package(ctx_impl, entry->bytecode, entry->bytecode_options, true);
                if (JS_IsException(val)) {
                    return nullptr;
                }
                auto *m = static_cast<JSModuleDef *>(JS_VALUE_GET_PTR(val));
                JS_FreeValue(ctx, val);
                return m;
            }
        }
    }

    // 2. Delegate to runtime.module_loader.
    auto loader_ref = ctx_impl->runtime_impl()->get_module_loader();
    auto *loader = godot::Object::cast_to<godot::JSModuleLoader>(loader_ref.ptr());
    if (!loader) {
        JS_ThrowReferenceError(ctx, "Module '%s' not found (no JSModuleLoader configured)", module_name ? module_name : "");
        return nullptr;
    }

    godot::Variant loaded;
    {
        ModuleRegistry::LoaderScope scope(ctx_impl->modules());
        loaded = loader->load_module(mod_name);
    }

    switch (loaded.get_type()) {
        case godot::Variant::STRING:
            return compile_source_to_module(ctx, mod_name, static_cast<godot::String>(loaded));
        case godot::Variant::DICTIONARY:
            return create_synthetic_module(ctx_impl, mod_name, static_cast<godot::Dictionary>(loaded));
        case godot::Variant::PACKED_BYTE_ARRAY: {
            godot::Ref<godot::JSBytecodeOptions> opts = loader->get_bytecode_options();
            if (auto *res_loader = godot::Object::cast_to<godot::JSResourceModuleLoader>(loader)) {
                if (!res_loader->get_allow_bytecode()) {
                    JS_ThrowTypeError(ctx, "Bytecode loading is disabled on JSResourceModuleLoader for '%s'",
                                      module_name ? module_name : "");
                    return nullptr;
                }
                if (opts.is_null()) {
                    // Explicit allow_bytecode=true on local resource loader without verify_key permits local cache.
                    opts.instantiate();
                    opts->set_allow_untrusted(true);
                }
            } else if (opts.is_null()) {
                opts.instantiate();
                opts->set_allow_untrusted(false);
            }
            JSValue val = load_bytecode_package(ctx_impl, static_cast<godot::PackedByteArray>(loaded), opts, true);
            if (JS_IsException(val)) {
                return nullptr;
            }
            auto *m = static_cast<JSModuleDef *>(JS_VALUE_GET_PTR(val));
            JS_FreeValue(ctx, val);
            return m;
        }
        case godot::Variant::OBJECT: {
            godot::Object *obj = loaded;
            if (auto *err = godot::Object::cast_to<godot::JSError>(obj)) {
                godot::CharString msg = err->get_message().utf8();
                JS_ThrowReferenceError(ctx, "%s", msg.get_data());
                return nullptr;
            }
            break;
        }
        default:
            break;
    }

    JS_ThrowReferenceError(ctx, "Module '%s' could not be loaded", module_name ? module_name : "");
    return nullptr;
}

} // namespace

void register_module_system_on_runtime(::JSRuntime *raw_rt, JSRuntimeImpl *rt_impl, const RuntimeClassIDs &ids) {
    JSClassDef def{};
    def.class_name = "GodotSyntheticModulePrivate";
    def.finalizer = &synthetic_private_finalizer;
    JS_NewClass(raw_rt, ids.synthetic_module_private, &def);

    JS_SetModuleLoaderFunc(raw_rt, &gdjs_module_normalize, &gdjs_module_loader, rt_impl);
}

JSModuleDef *create_synthetic_module(
    JSContextImpl *ctx_impl,
    const godot::String &module_name,
    const godot::Dictionary &exports) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    godot::CharString name_utf8 = module_name.utf8();

    JSModuleDef *m = JS_NewCModule(raw_ctx, name_utf8.get_data(), &gdjs_synthetic_module_init);
    if (!m) {
        return nullptr;
    }

    godot::Array keys = exports.keys();
    bool has_default = false;
    for (int64_t i = 0; i < keys.size(); ++i) {
        godot::String k = keys[i];
        if (k == "default") {
            has_default = true;
        }
        godot::CharString k_utf8 = k.utf8();
        if (JS_AddModuleExport(raw_ctx, m, k_utf8.get_data()) < 0) {
            return nullptr;
        }
    }
    if (!has_default) {
        if (JS_AddModuleExport(raw_ctx, m, "default") < 0) {
            return nullptr;
        }
    }

    // Attach exports dictionary via QuickJS-NG JS_SetModulePrivateValue!
    auto *rt_impl = ctx_impl->runtime_impl().get();
    JSValue priv = JS_NewObjectClass(raw_ctx, rt_impl->class_ids().synthetic_module_private);
    if (JS_IsException(priv)) {
        return nullptr;
    }
    void *mem = js_malloc(raw_ctx, sizeof(SyntheticPrivateOpaque));
    if (!mem) {
        JS_FreeValue(raw_ctx, priv);
        JS_ThrowOutOfMemory(raw_ctx);
        return nullptr;
    }
    auto *opaque = new (mem) SyntheticPrivateOpaque{exports};
    JS_SetOpaque(priv, opaque);

    if (JS_SetModulePrivateValue(raw_ctx, m, priv) < 0) {
        JS_FreeValue(raw_ctx, priv);
        return nullptr;
    }
    return m;
}

godot::Variant compile_to_bytecode_package(
    JSContextImpl *ctx_impl,
    const godot::String &code,
    const godot::String &name,
    bool as_module) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    godot::CharString code_utf8 = code.utf8();
    godot::CharString name_utf8 = name.utf8();

    int flags = (as_module ? JS_EVAL_TYPE_MODULE : JS_EVAL_TYPE_GLOBAL) | JS_EVAL_FLAG_COMPILE_ONLY;
    JSValue obj = JS_Eval(raw_ctx, code_utf8.get_data(), static_cast<size_t>(code_utf8.length()), name_utf8.get_data(), flags);
    if (JS_IsException(obj)) {
        return extract_js_error(raw_ctx, godot::JSError::SYNTAX_ERROR, false);
    }

    size_t raw_len = 0;
    uint8_t *raw_buf = JS_WriteObject(raw_ctx, &raw_len, obj, JS_WRITE_OBJ_BYTECODE);
    JS_FreeValue(raw_ctx, obj);
    if (!raw_buf) {
        return extract_js_error(raw_ctx, godot::JSError::RUNTIME_ERROR, false);
    }

    // Header: magic(4) + format_ver(2) + abi_ver(2) + qjs_ver(4) + flags(1) + sig_len(2) = 15 bytes
    constexpr size_t kHeaderSize = 15;
    godot::PackedByteArray out;
    out.resize(static_cast<int64_t>(kHeaderSize + raw_len));
    uint8_t *dst = out.ptrw();
    std::memcpy(dst, kBytecodeMagic, 4);
    std::memcpy(dst + 4, &kBytecodeFormatVersion, 2);
    std::memcpy(dst + 6, &kPluginAbiVersion, 2);
    std::memcpy(dst + 8, &kQuickJsVersionTag, 4);
    dst[12] = as_module ? 1 : 0;
    uint16_t sig_len = 0;
    std::memcpy(dst + 13, &sig_len, 2);
    std::memcpy(dst + kHeaderSize, raw_buf, raw_len);

    js_free(raw_ctx, raw_buf);
    return out;
}

godot::PackedByteArray sign_bytecode_package(
    const godot::PackedByteArray &pkg,
    const godot::PackedByteArray &key) {
    constexpr size_t kHeaderSize = 15;
    if (key.is_empty() || static_cast<size_t>(pkg.size()) <= kHeaderSize) {
        return godot::PackedByteArray();
    }
    const uint8_t *src = pkg.ptr();
    if (std::memcmp(src, kBytecodeMagic, 4) != 0) {
        return godot::PackedByteArray();
    }
    uint16_t old_sig_len = 0;
    std::memcpy(&old_sig_len, src + 13, 2);
    if (static_cast<size_t>(pkg.size()) <= kHeaderSize + old_sig_len) {
        return godot::PackedByteArray();
    }

    const uint8_t *payload = src + kHeaderSize + old_sig_len;
    size_t payload_len = static_cast<size_t>(pkg.size()) - kHeaderSize - old_sig_len;

    godot::PackedByteArray payload_arr;
    payload_arr.resize(static_cast<int64_t>(payload_len));
    std::memcpy(payload_arr.ptrw(), payload, payload_len);

    godot::Ref<godot::Crypto> crypto;
    crypto.instantiate();
    godot::PackedByteArray sig = crypto->hmac_digest(godot::HashingContext::HASH_SHA256, key, payload_arr);
    if (sig.size() != 32) {
        return godot::PackedByteArray();
    }

    godot::PackedByteArray out;
    out.resize(static_cast<int64_t>(kHeaderSize + 32 + payload_len));
    uint8_t *dst = out.ptrw();
    std::memcpy(dst, src, 13);
    uint16_t new_sig_len = 32;
    std::memcpy(dst + 13, &new_sig_len, 2);
    std::memcpy(dst + kHeaderSize, sig.ptr(), 32);
    std::memcpy(dst + kHeaderSize + 32, payload, payload_len);
    return out;
}

JSValue load_bytecode_package(
    JSContextImpl *ctx_impl,
    const godot::PackedByteArray &pkg,
    const godot::Ref<godot::JSBytecodeOptions> &options,
    bool expect_module) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    constexpr size_t kHeaderSize = 15;

    bool allow_untrusted = options.is_valid() && options->get_allow_untrusted();
    bool has_key = options.is_valid() && !options->get_verify_key().is_empty();
    if (!allow_untrusted && !has_key) {
        return JS_ThrowTypeError(raw_ctx, "Refusing to load unsigned bytecode without allow_untrusted=true or verify_key");
    }

    if (static_cast<size_t>(pkg.size()) <= kHeaderSize) {
        return JS_ThrowTypeError(raw_ctx, "Invalid bytecode package: truncated header");
    }

    const uint8_t *src = pkg.ptr();
    if (std::memcmp(src, kBytecodeMagic, 4) != 0) {
        return JS_ThrowTypeError(raw_ctx, "Invalid bytecode package: bad magic");
    }

    uint16_t fmt_ver = 0;
    uint16_t abi_ver = 0;
    uint32_t qjs_ver = 0;
    uint16_t sig_len = 0;
    std::memcpy(&fmt_ver, src + 4, 2);
    std::memcpy(&abi_ver, src + 6, 2);
    std::memcpy(&qjs_ver, src + 8, 4);
    bool is_mod = (src[12] != 0);
    std::memcpy(&sig_len, src + 13, 2);

    if (fmt_ver != kBytecodeFormatVersion || abi_ver != kPluginAbiVersion || qjs_ver != kQuickJsVersionTag) {
        return JS_ThrowTypeError(raw_ctx, "Bytecode package version mismatch");
    }
    if (is_mod != expect_module) {
        return JS_ThrowTypeError(raw_ctx, "Bytecode package type mismatch (module vs script)");
    }
    if (static_cast<size_t>(pkg.size()) <= kHeaderSize + sig_len) {
        return JS_ThrowTypeError(raw_ctx, "Invalid bytecode package: truncated payload");
    }

    const uint8_t *payload = src + kHeaderSize + sig_len;
    size_t payload_len = static_cast<size_t>(pkg.size()) - kHeaderSize - sig_len;

    if (has_key) {
        if (sig_len != 32) {
            return JS_ThrowTypeError(raw_ctx, "Bytecode signature missing or invalid length (expected 32-byte HMAC-SHA256)");
        }
        godot::Ref<godot::Crypto> crypto;
        crypto.instantiate();
        godot::PackedByteArray payload_arr;
        payload_arr.resize(static_cast<int64_t>(payload_len));
        std::memcpy(payload_arr.ptrw(), payload, payload_len);
        godot::PackedByteArray expected_sig = crypto->hmac_digest(godot::HashingContext::HASH_SHA256, options->get_verify_key(), payload_arr);
        if (expected_sig.size() != 32 || std::memcmp(expected_sig.ptr(), src + kHeaderSize, 32) != 0) {
            return JS_ThrowTypeError(raw_ctx, "Bytecode HMAC-SHA256 signature verification failed");
        }
    }

    return JS_ReadObject(raw_ctx, payload, payload_len, JS_READ_OBJ_BYTECODE);
}

} // namespace gdjs
