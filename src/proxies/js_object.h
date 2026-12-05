#pragma once

#include <memory>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <quickjs.h>

#include "core/handle_registry.h"

namespace gdjs {
class JSContextImpl;
}

namespace godot {

class JSContext;
class JSFunction;

class JSObject : public RefCounted, public gdjs::TrackedJSHandle {
    GDCLASS(JSObject, RefCounted)

public:
    JSObject() = default;
    ~JSObject() override;

    static Ref<JSObject> create(const std::shared_ptr<gdjs::JSContextImpl> &p_ctx_impl, JSValueConst p_val);

    bool is_valid() const;
    Ref<JSContext> get_context() const;
    std::weak_ptr<gdjs::JSContextImpl> context_impl_weak() const noexcept { return ctx_impl_weak_; }

    Variant get_property(const StringName &p_name);
    bool set_property(const StringName &p_name, const Variant &p_value);
    bool has_property(const StringName &p_name);
    bool delete_property(const StringName &p_name);
    PackedStringArray get_own_property_names();

    Variant call_method(const StringName &p_method_name, const Array &p_args = Array());

    bool is_array() const;
    bool instanceof_class(const Ref<JSFunction> &p_constructor) const;
    Dictionary to_dictionary(int64_t p_max_depth = 8);
    Array to_array(int64_t p_max_depth = 8);

protected:
    static void _bind_methods();
    bool _get(const StringName &p_name, Variant &r_ret) const;
    bool _set(const StringName &p_name, const Variant &p_value);

private:
    void release_handle();
    std::weak_ptr<gdjs::JSContextImpl> ctx_impl_weak_;
};

} // namespace godot
