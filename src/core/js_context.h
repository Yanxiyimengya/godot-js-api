#pragma once

#include <atomic>
#include <cstdint>
#include <memory>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <quickjs.h>

#include "core/handle_registry.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/object_bindings.h"

namespace godot {
class JSContext;
class JSObject;
class JSClassBuilder;
class JSBytecodeOptions;
} // namespace godot

namespace gdjs {

class ClassRegistry;
class ModuleRegistry;
class SignalConnections;

struct ContextStats {
    int64_t handles = 0;
    int64_t names = 0;
    int64_t members = 0;
    int64_t wrappers = 0;
    int64_t modules = 0;
    int64_t connections = 0;
};

class JSContextImpl : public std::enable_shared_from_this<JSContextImpl> {
public:
    JSContextImpl(
        godot::JSContext *owner_godot_obj,
        std::shared_ptr<JSRuntimeImpl> rt_impl,
        uint32_t capabilities);
    ~JSContextImpl();

    JSContextImpl(const JSContextImpl &) = delete;
    JSContextImpl &operator=(const JSContextImpl &) = delete;

    ::JSContext *raw_context() const noexcept { return raw_ctx_; }
    const std::shared_ptr<JSRuntimeImpl> &runtime_impl() const noexcept { return rt_impl_; }
    HandleRegistry &handle_registry() noexcept { return handle_registry_; }
    ObjectBindings &bindings() noexcept { return bindings_; }
    void accumulate_stats(ContextStats &stats) const;
    ClassRegistry &classes() noexcept;
    ModuleRegistry &modules() noexcept;
    SignalConnections &connections() noexcept;
    bool has_capability(uint32_t capability) const noexcept { return (capabilities_ & capability) != 0; }
    bool is_disposed() const noexcept {
        return dispose_requested_.load(std::memory_order_acquire) || rt_impl_->is_disposed();
    }
    bool check_owner_thread() const noexcept { return rt_impl_ && rt_impl_->thread_guard().is_owner_thread(); }

    bool int64_as_bigint() const noexcept { return int64_as_bigint_; }
    void set_int64_as_bigint(bool enabled) noexcept { int64_as_bigint_ = enabled; }

    void emit_error(const godot::Ref<godot::JSError> &err);
    void clear_owner_pointer() noexcept { owner_godot_obj_ = nullptr; }
    godot::JSContext *owner_godot_obj() const noexcept { return owner_godot_obj_; }

    void dispose();
    void finalize_dispose();

private:
    void init_intrinsics(uint32_t capabilities);
    godot::JSContext *owner_godot_obj_ = nullptr;
    std::shared_ptr<JSRuntimeImpl> rt_impl_;
    ::JSContext *raw_ctx_ = nullptr;
    HandleRegistry handle_registry_;
    ObjectBindings bindings_;
    uint32_t capabilities_;
    struct Resources;
    std::unique_ptr<Resources> resources_;

    std::atomic<bool> dispose_requested_{false};
    bool finalized_ = false;
    bool int64_as_bigint_ = false;
};

} // namespace gdjs

namespace godot {

class JSContext : public RefCounted {
    GDCLASS(JSContext, RefCounted)

public:
    JSContext();
    ~JSContext() override;

    static Ref<JSContext> create_with_runtime(
        const Ref<JSRuntime> &p_runtime,
        uint32_t p_capabilities = JSRuntime::CAP_DEFAULT);

    Ref<JSRuntime> get_runtime() const { return runtime_ref_; }
    Ref<JSObject> get_global_object();
    bool is_disposed() const;
    void dispose();

    bool get_int64_as_bigint() const;
    void set_int64_as_bigint(bool p_enabled);

    // Evaluation & compilation
    Variant eval(const String &p_code, const String &p_filename = "<eval>");
    Variant eval_module(const String &p_code, const String &p_module_name);
    Variant eval_file(const String &p_path, bool p_as_module = true);
    Variant compile_script(const String &p_code, const String &p_filename = "<script>");
    Variant compile_module(const String &p_code, const String &p_module_name);
    PackedByteArray sign_bytecode(const PackedByteArray &p_bytecode, const PackedByteArray &p_key);
    Variant eval_bytecode(const PackedByteArray &p_bytecode, const Ref<JSBytecodeOptions> &p_options = Ref<JSBytecodeOptions>());

    // Globals
    bool set_global(const StringName &p_name, const Variant &p_value);
    Variant get_global(const StringName &p_name);
    bool has_global(const StringName &p_name);
    bool delete_global(const StringName &p_name);

    // Module registration
    Error register_module(const String &p_module_name, const Dictionary &p_exports);
    Error register_module_source(const String &p_module_name, const String &p_source_code);
    Error register_module_bytecode(const String &p_module_name, const PackedByteArray &p_bytecode, const Ref<JSBytecodeOptions> &p_options = Ref<JSBytecodeOptions>());
    bool unregister_module(const String &p_module_name);
    bool has_registered_module(const String &p_module_name) const;

    // Builtins, custom types & access policy
    Error register_builtin_types(const PackedStringArray &p_type_names);
    void register_all_builtin_types();
    Error expose_script_class(const StringName &p_js_class_name, const Ref<Script> &p_script);
    Ref<JSClassBuilder> define_class(const StringName &p_js_class_name, bool p_register_as_global = true);
    void set_excluded_members(const PackedStringArray &members);

    const std::shared_ptr<gdjs::JSContextImpl> &impl() const noexcept { return impl_; }

protected:
    static void _bind_methods();

private:
    JSContext(const Ref<JSRuntime> &p_runtime, uint32_t p_capabilities);
    void init_internal(const Ref<JSRuntime> &p_runtime, uint32_t p_capabilities);

    Ref<JSRuntime> runtime_ref_;
    std::shared_ptr<gdjs::JSContextImpl> impl_;
};

} // namespace godot
