#pragma once

#include <memory>
#include <unordered_map>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <quickjs.h>

#include "core/js_context.h"

namespace gdjs {

struct RuntimeClassIDs;

struct CustomPropertyDef {
    godot::Callable getter;
    godot::Callable setter;
};

struct CustomClassDescriptor {
    godot::StringName class_name;
    godot::Callable constructor;
    std::unordered_map<godot::StringName, godot::Callable, StringNameHash> methods;
    std::unordered_map<godot::StringName, CustomPropertyDef, StringNameHash> properties;
    std::unordered_map<godot::StringName, godot::Callable, StringNameHash> static_methods;
    std::unordered_map<godot::StringName, godot::Variant, StringNameHash> constants;
};

void register_custom_class_on_runtime(::JSRuntime *raw_rt, const RuntimeClassIDs &ids);

// Exposes a RefCounted-based GDScript class as a JS constructor.
godot::Error expose_script_class_in_context(
    JSContextImpl *ctx_impl,
    const godot::StringName &js_class_name,
    const godot::Ref<godot::Script> &script);

} // namespace gdjs

namespace godot {

class JSClassBuilder : public RefCounted {
    GDCLASS(JSClassBuilder, RefCounted)

public:
    JSClassBuilder() = default;
    ~JSClassBuilder() override = default;

    static Ref<JSClassBuilder> create(
        const std::shared_ptr<gdjs::JSContextImpl> &p_ctx_impl,
        const StringName &p_class_name,
        bool p_register_as_global);

    Ref<JSClassBuilder> set_constructor(const Callable &p_ctor);
    Ref<JSClassBuilder> add_method(const StringName &p_name, const Callable &p_callback);
    Ref<JSClassBuilder> add_property(const StringName &p_name, const Callable &p_getter, const Callable &p_setter = Callable());
    Ref<JSClassBuilder> add_static_method(const StringName &p_name, const Callable &p_callback);
    Ref<JSClassBuilder> add_constant(const StringName &p_name, const Variant &p_value);
    Variant build();

protected:
    static void _bind_methods();

private:
    std::weak_ptr<gdjs::JSContextImpl> ctx_impl_weak_;
    std::shared_ptr<gdjs::CustomClassDescriptor> descriptor_;
    bool register_as_global_ = true;
    bool built_ = false;
};

} // namespace godot
