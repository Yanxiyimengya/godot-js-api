#pragma once

#include <memory>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <quickjs.h>

#include "core/handle_registry.h"

namespace gdjs {
class JSContextImpl;
}

namespace gdjs { struct Arguments; enum class CallKind; }

namespace godot {

class JSContext;

class JSFunction : public RefCounted, public gdjs::TrackedJSHandle {
    GDCLASS(JSFunction, RefCounted)

public:
    JSFunction() = default;
    ~JSFunction() override;

    static Ref<JSFunction> create(const std::shared_ptr<gdjs::JSContextImpl> &p_ctx_impl, JSValueConst p_val);

    bool is_valid() const;
    Ref<JSContext> get_context() const;
    std::weak_ptr<gdjs::JSContextImpl> context_impl_weak() const noexcept { return ctx_impl_weak_; }

    Variant invoke(const Variant **p_args, GDExtensionInt p_arg_count, GDExtensionCallError &r_error);
    Variant invokev(const Array &p_args);
    Variant call_with_this(const Variant &p_this_arg, const Array &p_args = Array());
    Variant construct(const Array &p_args = Array());
    Callable to_callable();

protected:
    static void _bind_methods();

private:
    Variant call_internal(gdjs::Arguments args, gdjs::CallKind kind, const Variant *receiver = nullptr);
    void release_handle();

    std::weak_ptr<gdjs::JSContextImpl> ctx_impl_weak_;
};

} // namespace godot
