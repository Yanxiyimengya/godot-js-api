#include "modules/js_module_loader.h"

#include <vector>

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/core/class_db.hpp>

#include "core/js_error.h"

namespace godot {

namespace {

bool has_forbidden_chars(const String &p_str) {
    for (int64_t i = 0; i < p_str.length(); ++i) {
        char32_t c = p_str[i];
        if (c == 0 || c < 0x20) {
            return true;
        }
    }
    return false;
}

// Splits a Godot resource path into scheme (e.g. "res://") and relative remainder.
// Returns false if no valid scheme is present.
bool split_scheme(const String &p_path, String &r_scheme, String &r_rest) {
    int64_t idx = p_path.find("://");
    if (idx <= 0) {
        return false;
    }
    r_scheme = p_path.substr(0, idx + 3);
    r_rest = p_path.substr(idx + 3);
    return true;
}

// Canonicalizes slash-separated path segments, resolving "." and "..".
// Returns false if ".." attempts to traverse above root or if any segment is invalid.
bool normalize_segments(const String &p_rel_path, std::vector<String> &r_segments) {
    r_segments.clear();
    String unified = p_rel_path.replace("\\", "/");
    PackedStringArray parts = unified.split("/", false);

    for (int64_t i = 0; i < parts.size(); ++i) {
        const String &seg = parts[i];
        if (seg.is_empty() || seg == ".") {
            continue;
        }
        if (seg == "..") {
            if (r_segments.empty()) {
                return false;
            }
            r_segments.pop_back();
            continue;
        }
        // Reject colons inside path segments (prevents drive letters or injected schemes).
        if (seg.find(":") != -1) {
            return false;
        }
        r_segments.push_back(seg);
    }
    return true;
}

String join_segments(const std::vector<String> &p_segments) {
    String out;
    for (size_t i = 0; i < p_segments.size(); ++i) {
        if (i > 0) {
            out += "/";
        }
        out += p_segments[i];
    }
    return out;
}

// Normalizes a root prefix (e.g. "res://scripts" -> "res://scripts/").
// Returns false if the prefix is empty or malformed.
bool normalize_root_prefix(const String &p_prefix, String &r_scheme, String &r_canonical_prefix) {
    if (p_prefix.is_empty() || has_forbidden_chars(p_prefix)) {
        return false;
    }

    String unified = p_prefix.replace("\\", "/");
    String rest;
    if (!split_scheme(unified, r_scheme, rest)) {
        return false;
    }

    std::vector<String> segs;
    if (!normalize_segments(rest, segs)) {
        return false;
    }

    r_canonical_prefix = r_scheme;
    if (!segs.empty()) {
        r_canonical_prefix += join_segments(segs);
        r_canonical_prefix += "/";
    }
    return true;
}

} // namespace

// -----------------------------------------------------------------------------
// JSBytecodeOptions
// -----------------------------------------------------------------------------

void JSBytecodeOptions::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_verify_key"), &JSBytecodeOptions::get_verify_key);
    ClassDB::bind_method(D_METHOD("set_verify_key", "key"), &JSBytecodeOptions::set_verify_key);
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_BYTE_ARRAY, "verify_key"), "set_verify_key", "get_verify_key");

    ClassDB::bind_method(D_METHOD("get_allow_untrusted"), &JSBytecodeOptions::get_allow_untrusted);
    ClassDB::bind_method(D_METHOD("set_allow_untrusted", "allow"), &JSBytecodeOptions::set_allow_untrusted);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "allow_untrusted"), "set_allow_untrusted", "get_allow_untrusted");
}

// -----------------------------------------------------------------------------
// JSModuleLoader
// -----------------------------------------------------------------------------

String JSModuleLoader::resolve_specifier(const String &p_base_name, const String &p_specifier) {
    String ret;
    if (GDVIRTUAL_CALL(_resolve_specifier, p_base_name, p_specifier, ret)) {
        return ret;
    }
    return _resolve_specifier_impl(p_base_name, p_specifier);
}

Variant JSModuleLoader::load_module(const String &p_module_name) {
    Variant ret;
    if (GDVIRTUAL_CALL(_load_module, p_module_name, ret)) {
        return ret;
    }
    return _load_module_impl(p_module_name);
}

String JSModuleLoader::_resolve_specifier_impl(const String & /*p_base_name*/, const String & /*p_specifier*/) {
    return String();
}

Variant JSModuleLoader::_load_module_impl(const String &p_module_name) {
    return JSError::create(
        JSError::MODULE_ERROR,
        "JSModuleLoader._load_module is not implemented for: " + p_module_name,
        "ModuleError");
}

void JSModuleLoader::_bind_methods() {
    ClassDB::bind_method(D_METHOD("resolve_specifier", "base_name", "specifier"), &JSModuleLoader::resolve_specifier);
    ClassDB::bind_method(D_METHOD("load_module", "module_name"), &JSModuleLoader::load_module);

    ClassDB::bind_method(D_METHOD("get_bytecode_options"), &JSModuleLoader::get_bytecode_options);
    ClassDB::bind_method(D_METHOD("set_bytecode_options", "options"), &JSModuleLoader::set_bytecode_options);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "bytecode_options", PROPERTY_HINT_RESOURCE_TYPE, "JSBytecodeOptions"),
                 "set_bytecode_options", "get_bytecode_options");

    GDVIRTUAL_BIND(_resolve_specifier, "base_name", "specifier");
    GDVIRTUAL_BIND(_load_module, "module_name");
}

// -----------------------------------------------------------------------------
// JSResourceModuleLoader
// -----------------------------------------------------------------------------

JSResourceModuleLoader::JSResourceModuleLoader() {
    allowed_extensions_.push_back(".js");
    allowed_extensions_.push_back(".mjs");
}

bool JSResourceModuleLoader::is_extension_allowed(const String &p_path) const {
    if (allowed_extensions_.is_empty()) {
        return false;
    }
    String lower_path = p_path.to_lower();
    for (int64_t i = 0; i < allowed_extensions_.size(); ++i) {
        String ext = allowed_extensions_[i].to_lower();
        if (ext.is_empty()) {
            continue;
        }
        if (!ext.begins_with(".")) {
            ext = "." + ext;
        }
        if (lower_path.ends_with(ext)) {
            return true;
        }
    }
    return false;
}

String JSResourceModuleLoader::normalize_and_validate_path(
    const String &p_base_name,
    const String &p_specifier) const {
    if (p_specifier.is_empty() || has_forbidden_chars(p_specifier)) {
        return String();
    }

    String root_scheme;
    String canonical_root;
    if (!normalize_root_prefix(root_prefix_, root_scheme, canonical_root)) {
        return String();
    }

    String unified_spec = p_specifier.replace("\\", "/");
    String candidate_rest;

    String spec_scheme;
    String spec_rest;
    if (split_scheme(unified_spec, spec_scheme, spec_rest)) {
        // Explicit scheme must match root_prefix scheme (e.g. "res://").
        if (spec_scheme != root_scheme) {
            return String();
        }
        candidate_rest = spec_rest;
    } else {
        // Reject Windows drive letters or bare scheme-like colons.
        if (unified_spec.find(":") != -1) {
            return String();
        }

        if (unified_spec.begins_with("./") || unified_spec.begins_with("../") ||
            unified_spec == "." || unified_spec == "..") {
            // Resolve relative to base_name's directory if base_name is within root_prefix.
            String base_dir_rest;
            bool base_valid = false;
            if (!p_base_name.is_empty() && !has_forbidden_chars(p_base_name)) {
                String unified_base = p_base_name.replace("\\", "/");
                String base_scheme;
                String base_rest;
                if (split_scheme(unified_base, base_scheme, base_rest) && base_scheme == root_scheme) {
                    std::vector<String> base_segs;
                    if (normalize_segments(base_rest, base_segs)) {
                        String norm_base = root_scheme + join_segments(base_segs);
                        if (norm_base.begins_with(canonical_root)) {
                            if (!base_segs.empty()) {
                                base_segs.pop_back(); // Strip filename to get directory.
                            }
                            base_dir_rest = join_segments(base_segs);
                            base_valid = true;
                        }
                    }
                }
            }

            if (base_valid) {
                candidate_rest = base_dir_rest.is_empty() ? unified_spec : (base_dir_rest + "/" + unified_spec);
            } else {
                String root_rel = canonical_root.substr(root_scheme.length());
                candidate_rest = root_rel + unified_spec;
            }
        } else {
            // Bare or leading-slash path: resolve relative to canonical_root.
            String trimmed = unified_spec;
            while (trimmed.begins_with("/")) {
                trimmed = trimmed.substr(1);
            }
            String root_rel = canonical_root.substr(root_scheme.length());
            candidate_rest = root_rel + trimmed;
        }
    }

    std::vector<String> final_segs;
    if (!normalize_segments(candidate_rest, final_segs) || final_segs.empty()) {
        return String();
    }

    String normalized = root_scheme + join_segments(final_segs);

    // Strictly enforce root_prefix containment (prevents ".." traversal and prefix-collision like "res://scripts_evil/").
    if (!normalized.begins_with(canonical_root) || normalized.length() <= canonical_root.length()) {
        return String();
    }

    // Enforce extension allowlist.
    if (!is_extension_allowed(normalized)) {
        return String();
    }

    return normalized;
}

String JSResourceModuleLoader::_resolve_specifier_impl(const String &p_base_name, const String &p_specifier) {
    return normalize_and_validate_path(p_base_name, p_specifier);
}

Variant JSResourceModuleLoader::_load_module_impl(const String &p_module_name) {
    // Re-validate path on load as defense in depth.
    String validated_path = normalize_and_validate_path(String(), p_module_name);
    if (validated_path.is_empty()) {
        return JSError::create(
            JSError::SECURITY_ERROR,
            "Module path rejected by JSResourceModuleLoader: " + p_module_name,
            "SecurityError");
    }

    // 1. Try loading via ResourceLoader (supports JSScriptResource exported inside .pck).
    ResourceLoader *rl = ResourceLoader::get_singleton();
    if (rl && rl->exists(validated_path)) {
        Ref<Resource> res = rl->load(validated_path);
        if (res.is_valid()) {
            Variant src = res->get("source_code");
            if (src.get_type() == Variant::STRING) {
                return src;
            }
        }
    }

    // 2. Fallback to FileAccess.
    if (FileAccess::file_exists(validated_path)) {
        Ref<FileAccess> file = FileAccess::open(validated_path, FileAccess::READ);
        if (file.is_valid()) {
            String lower = validated_path.to_lower();
            if (allow_bytecode_ && (lower.ends_with(".jsc") || lower.ends_with(".jsb"))) {
                int64_t len = static_cast<int64_t>(file->get_length());
                return file->get_buffer(len);
            }
            return file->get_as_text();
        }
    }

    return JSError::create(
        JSError::MODULE_ERROR,
        "Failed to load module resource: " + validated_path,
        "ModuleError");
}

void JSResourceModuleLoader::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_root_prefix"), &JSResourceModuleLoader::get_root_prefix);
    ClassDB::bind_method(D_METHOD("set_root_prefix", "prefix"), &JSResourceModuleLoader::set_root_prefix);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "root_prefix"), "set_root_prefix", "get_root_prefix");

    ClassDB::bind_method(D_METHOD("get_allowed_extensions"), &JSResourceModuleLoader::get_allowed_extensions);
    ClassDB::bind_method(D_METHOD("set_allowed_extensions", "extensions"), &JSResourceModuleLoader::set_allowed_extensions);
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "allowed_extensions"), "set_allowed_extensions", "get_allowed_extensions");

    ClassDB::bind_method(D_METHOD("get_allow_bytecode"), &JSResourceModuleLoader::get_allow_bytecode);
    ClassDB::bind_method(D_METHOD("set_allow_bytecode", "allow"), &JSResourceModuleLoader::set_allow_bytecode);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "allow_bytecode"), "set_allow_bytecode", "get_allow_bytecode");
}

// -----------------------------------------------------------------------------
// JSMemoryModuleLoader
// -----------------------------------------------------------------------------

void JSMemoryModuleLoader::put_source(const String &p_name, const String &p_code) {
    if (p_name.is_empty()) {
        return;
    }
    modules_[p_name] = p_code;
}

void JSMemoryModuleLoader::put_bytecode(const String &p_name, const PackedByteArray &p_bytes) {
    if (p_name.is_empty()) {
        return;
    }
    modules_[p_name] = p_bytes;
}

bool JSMemoryModuleLoader::has_module(const String &p_name) const {
    return modules_.has(p_name);
}

bool JSMemoryModuleLoader::remove_module(const String &p_name) {
    return modules_.erase(p_name);
}

void JSMemoryModuleLoader::clear() {
    modules_.clear();
}

String JSMemoryModuleLoader::_resolve_specifier_impl(const String &p_base_name, const String &p_specifier) {
    if (p_specifier.is_empty() || has_forbidden_chars(p_specifier)) {
        return String();
    }

    // Exact match in memory table takes priority (supports virtual names like "game:utils").
    if (modules_.has(p_specifier)) {
        return p_specifier;
    }

    String unified_spec = p_specifier.replace("\\", "/");
    if (unified_spec.begins_with("./") || unified_spec.begins_with("../")) {
        String base_scheme;
        String base_dir;
        if (!p_base_name.is_empty()) {
            String unified_base = p_base_name.replace("\\", "/");
            String base_rest;
            if (split_scheme(unified_base, base_scheme, base_rest)) {
                int64_t last_slash = base_rest.rfind("/");
                if (last_slash >= 0) {
                    base_dir = base_rest.substr(0, last_slash);
                }
            } else {
                int64_t last_slash = unified_base.rfind("/");
                if (last_slash >= 0) {
                    base_dir = unified_base.substr(0, last_slash);
                }
            }
        }
        String combined = base_dir.is_empty() ? unified_spec : (base_dir + "/" + unified_spec);
        std::vector<String> segs;
        if (!normalize_segments(combined, segs) || segs.empty()) {
            return String();
        }
        return base_scheme + join_segments(segs);
    }

    return p_specifier;
}

Variant JSMemoryModuleLoader::_load_module_impl(const String &p_module_name) {
    if (modules_.has(p_module_name)) {
        return modules_[p_module_name];
    }
    return JSError::create(
        JSError::MODULE_ERROR,
        "Module not found in JSMemoryModuleLoader: " + p_module_name,
        "ModuleError");
}

void JSMemoryModuleLoader::_bind_methods() {
    ClassDB::bind_method(D_METHOD("put_source", "name", "code"), &JSMemoryModuleLoader::put_source);
    ClassDB::bind_method(D_METHOD("put_bytecode", "name", "bytes"), &JSMemoryModuleLoader::put_bytecode);
    ClassDB::bind_method(D_METHOD("has_module", "name"), &JSMemoryModuleLoader::has_module);
    ClassDB::bind_method(D_METHOD("remove_module", "name"), &JSMemoryModuleLoader::remove_module);
    ClassDB::bind_method(D_METHOD("clear"), &JSMemoryModuleLoader::clear);
}

} // namespace godot
