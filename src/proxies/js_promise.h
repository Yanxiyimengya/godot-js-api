#pragma once

#include <memory>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/binder_common.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <quickjs.h>

#include "core/handle_registry.h"

namespace gdjs {
class JSContextImpl;
}

namespace godot {

class JSContext;

class JSPromise : public RefCounted, public gdjs::TrackedJSHandle {
    GDCLASS(JSPromise, RefCounted)

public:
    enum State {
        PENDING = 0,
        FULFILLED = 1,
        REJECTED = 2,
    };

    JSPromise() = default;
    ~JSPromise() override;

    static Ref<JSPromise> create(const std::shared_ptr<gdjs::JSContextImpl> &p_ctx_impl, JSValueConst p_promise,
                                 JSValueConst module_namespace = JS_UNDEFINED);

    bool is_valid() const;
    State get_state() const { return state_; }
    Variant get_result() const { return result_; }
    std::weak_ptr<gdjs::JSContextImpl> context_impl_weak() const noexcept { return ctx_impl_weak_; }

    // Internal settlement hooks called by QuickJS then/catch callbacks or deferred emission.
    void on_settled(bool p_rejected, const Variant &p_value);

protected:
    static void _bind_methods();

private:
    void attach_reaction(const std::shared_ptr<gdjs::JSContextImpl> &ctx_impl, JSValueConst promise,
                         JSValueConst module_namespace);
    void emit_settled_signals(bool p_rejected, const Variant &p_value);
    void _emit_deferred_settlement();
    void release_handle();

    std::weak_ptr<gdjs::JSContextImpl> ctx_impl_weak_;
    State state_ = PENDING;
    Variant result_;
    bool signals_emitted_ = false;
};

} // namespace godot

VARIANT_ENUM_CAST(godot::JSPromise::State);
