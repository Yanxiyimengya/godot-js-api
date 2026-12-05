#pragma once

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class JSScriptResource : public Resource {
    GDCLASS(JSScriptResource, Resource)

public:
    JSScriptResource() = default;
    ~JSScriptResource() override = default;

    String get_source_code() const;
    void set_source_code(const String &p_source_code);

protected:
    static void _bind_methods();

private:
    String source_code_;
};

} // namespace godot
