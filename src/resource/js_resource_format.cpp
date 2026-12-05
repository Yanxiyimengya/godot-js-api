#include "resource/js_resource_format.h"
#include "resource/js_script_resource.h"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/class_db.hpp>

namespace godot {

// ============================================================================
// JSResourceFormatLoader
// ============================================================================

PackedStringArray JSResourceFormatLoader::_get_recognized_extensions() const {
    PackedStringArray exts;
    exts.push_back("js");
    exts.push_back("mjs");
    return exts;
}

bool JSResourceFormatLoader::_handles_type(const StringName &p_type) const {
    return p_type == StringName("JSScriptResource") || p_type == StringName("Resource");
}

String JSResourceFormatLoader::_get_resource_type(const String &p_path) const {
    String ext = p_path.get_extension().to_lower();
    if (ext == "js" || ext == "mjs") {
        return "JSScriptResource";
    }
    return "";
}

Variant JSResourceFormatLoader::_load(
    const String &p_path,
    const String & /*p_original_path*/,
    bool /*p_use_sub_threads*/,
    int32_t /*p_cache_mode*/) const {
    if (!FileAccess::file_exists(p_path)) {
        return static_cast<int64_t>(ERR_FILE_NOT_FOUND);
    }

    String source = FileAccess::get_file_as_string(p_path);
    Error open_err = FileAccess::get_open_error();
    if (open_err != OK) {
        return static_cast<int64_t>(open_err);
    }

    Ref<JSScriptResource> res;
    res.instantiate();
    res->set_source_code(source);
    return res;
}

void JSResourceFormatLoader::_bind_methods() {
    // Virtual methods are bound automatically by GDCLASS via register_virtuals.
}

// ============================================================================
// JSResourceFormatSaver
// ============================================================================

PackedStringArray JSResourceFormatSaver::_get_recognized_extensions(const Ref<Resource> &p_resource) const {
    PackedStringArray exts;
    if (_recognize(p_resource)) {
        exts.push_back("js");
        exts.push_back("mjs");
    }
    return exts;
}

bool JSResourceFormatSaver::_recognize(const Ref<Resource> &p_resource) const {
    return p_resource.is_valid() && Object::cast_to<JSScriptResource>(p_resource.ptr()) != nullptr;
}

Error JSResourceFormatSaver::_save(const Ref<Resource> &p_resource, const String &p_path, uint32_t /*p_flags*/) {
    if (p_resource.is_null()) {
        return ERR_INVALID_PARAMETER;
    }

    const auto *js_res = Object::cast_to<JSScriptResource>(p_resource.ptr());
    if (!js_res) {
        return ERR_INVALID_PARAMETER;
    }

    Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::WRITE);
    if (file.is_null()) {
        Error err = FileAccess::get_open_error();
        return err != OK ? err : ERR_CANT_OPEN;
    }

    file->store_string(js_res->get_source_code());
    file->flush();
    return OK;
}

void JSResourceFormatSaver::_bind_methods() {
    // Virtual methods are bound automatically by GDCLASS via register_virtuals.
}

} // namespace godot
