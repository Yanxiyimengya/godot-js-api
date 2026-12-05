#pragma once

#include <cstdint>

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/resource_format_loader.hpp>
#include <godot_cpp/classes/resource_format_saver.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

class JSResourceFormatLoader : public ResourceFormatLoader {
    GDCLASS(JSResourceFormatLoader, ResourceFormatLoader)

public:
    JSResourceFormatLoader() = default;
    ~JSResourceFormatLoader() override = default;

    PackedStringArray _get_recognized_extensions() const override;
    bool _handles_type(const StringName &p_type) const override;
    String _get_resource_type(const String &p_path) const override;
    Variant _load(
        const String &p_path,
        const String &p_original_path,
        bool p_use_sub_threads,
        int32_t p_cache_mode) const override;

protected:
    static void _bind_methods();
};

class JSResourceFormatSaver : public ResourceFormatSaver {
    GDCLASS(JSResourceFormatSaver, ResourceFormatSaver)

public:
    JSResourceFormatSaver() = default;
    ~JSResourceFormatSaver() override = default;

    PackedStringArray _get_recognized_extensions(const Ref<Resource> &p_resource) const override;
    bool _recognize(const Ref<Resource> &p_resource) const override;
    Error _save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags) override;

protected:
    static void _bind_methods();
};

} // namespace godot
