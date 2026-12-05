#include "resource/js_script_resource.h"

#include <godot_cpp/core/class_db.hpp>

namespace godot {

String JSScriptResource::get_source_code() const {
    return source_code_;
}

void JSScriptResource::set_source_code(const String &p_source_code) {
    if (source_code_ != p_source_code) {
        source_code_ = p_source_code;
        emit_changed();
    }
}

void JSScriptResource::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_source_code"), &JSScriptResource::get_source_code);
    ClassDB::bind_method(D_METHOD("set_source_code", "source_code"), &JSScriptResource::set_source_code);
    ADD_PROPERTY(
        PropertyInfo(Variant::STRING, "source_code", PROPERTY_HINT_MULTILINE_TEXT),
        "set_source_code",
        "get_source_code");
}

} // namespace godot
