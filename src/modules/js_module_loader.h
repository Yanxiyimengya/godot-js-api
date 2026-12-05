#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/binder_common.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

class JSBytecodeOptions : public RefCounted {
    GDCLASS(JSBytecodeOptions, RefCounted)

public:
    JSBytecodeOptions() = default;
    ~JSBytecodeOptions() override = default;

    PackedByteArray get_verify_key() const { return verify_key_; }
    void set_verify_key(const PackedByteArray &p_key) { verify_key_ = p_key; }

    bool get_allow_untrusted() const { return allow_untrusted_; }
    void set_allow_untrusted(bool p_allow) { allow_untrusted_ = p_allow; }

protected:
    static void _bind_methods();

private:
    PackedByteArray verify_key_;
    bool allow_untrusted_ = false;
};

class JSModuleLoader : public RefCounted {
    GDCLASS(JSModuleLoader, RefCounted)

public:
    JSModuleLoader() = default;
    ~JSModuleLoader() override = default;

    virtual String resolve_specifier(const String &p_base_name, const String &p_specifier);
    virtual Variant load_module(const String &p_module_name);

    Ref<JSBytecodeOptions> get_bytecode_options() const { return bytecode_options_; }
    void set_bytecode_options(const Ref<JSBytecodeOptions> &p_options) { bytecode_options_ = p_options; }

    GDVIRTUAL2R(String, _resolve_specifier, String, String)
    GDVIRTUAL1R(Variant, _load_module, String)

protected:
    virtual String _resolve_specifier_impl(const String &p_base_name, const String &p_specifier);
    virtual Variant _load_module_impl(const String &p_module_name);

    static void _bind_methods();

private:
    Ref<JSBytecodeOptions> bytecode_options_;
};

class JSResourceModuleLoader : public JSModuleLoader {
    GDCLASS(JSResourceModuleLoader, JSModuleLoader)

public:
    JSResourceModuleLoader();
    ~JSResourceModuleLoader() override = default;

    String get_root_prefix() const { return root_prefix_; }
    void set_root_prefix(const String &p_prefix) { root_prefix_ = p_prefix; }

    PackedStringArray get_allowed_extensions() const { return allowed_extensions_; }
    void set_allowed_extensions(const PackedStringArray &p_extensions) { allowed_extensions_ = p_extensions; }

    bool get_allow_bytecode() const { return allow_bytecode_; }
    void set_allow_bytecode(bool p_allow) { allow_bytecode_ = p_allow; }

protected:
    String _resolve_specifier_impl(const String &p_base_name, const String &p_specifier) override;
    Variant _load_module_impl(const String &p_module_name) override;

    static void _bind_methods();

private:
    bool is_extension_allowed(const String &p_path) const;
    String normalize_and_validate_path(const String &p_base_name, const String &p_specifier) const;

    String root_prefix_ = "res://";
    PackedStringArray allowed_extensions_;
    bool allow_bytecode_ = false;
};

class JSMemoryModuleLoader : public JSModuleLoader {
    GDCLASS(JSMemoryModuleLoader, JSModuleLoader)

public:
    JSMemoryModuleLoader() = default;
    ~JSMemoryModuleLoader() override = default;

    void put_source(const String &p_name, const String &p_code);
    void put_bytecode(const String &p_name, const PackedByteArray &p_bytes);
    bool has_module(const String &p_name) const;
    bool remove_module(const String &p_name);
    void clear();

protected:
    String _resolve_specifier_impl(const String &p_base_name, const String &p_specifier) override;
    Variant _load_module_impl(const String &p_module_name) override;

    static void _bind_methods();

private:
    Dictionary modules_;
};

} // namespace godot
