#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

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

namespace godot {
class JSContext;
class JSObject;
class JSClassBuilder;
class JSBytecodeOptions;
} // namespace godot

namespace gdjs {

struct CustomClassDescriptor;
struct RegisteredModuleEntry;

struct StringNameHash {
    size_t operator()(const godot::StringName &sn) const noexcept {
        return static_cast<size_t>(sn.hash());
    }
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
    size_t object_wrapper_count() const noexcept { return object_wrapper_cache_.size(); }
    size_t registered_module_count() const noexcept { return registered_modules_.size(); }
    void track_signal_connection(const godot::Signal &signal, const godot::Callable &callback);
    void untrack_signal_connection(const godot::Signal &signal, const godot::Callable &callback);
    size_t signal_connection_count() const noexcept { return signal_connections_.size(); }
    bool has_capability(uint32_t capability) const noexcept { return (capabilities_ & capability) != 0; }
    bool is_member_excluded(const godot::StringName &name) const { return !excluded_members_.empty() && excluded_members_.contains(name); }
    void set_excluded_members(const godot::PackedStringArray &members);

    bool is_disposed() const noexcept {
        return dispose_requested_.load(std::memory_order_acquire) || rt_impl_->is_disposed();
    }
    bool check_owner_thread() const noexcept { return rt_impl_ && rt_impl_->thread_guard().is_owner_thread(); }

    bool int64_as_bigint() const noexcept { return int64_as_bigint_; }
    void set_int64_as_bigint(bool enabled) noexcept { int64_as_bigint_ = enabled; }

    bool in_module_loader() const noexcept { return in_module_loader_; }
    void set_in_module_loader(bool flag) noexcept { in_module_loader_ = flag; }

    JSAtom get_atom(const godot::StringName &name);

    // Reverse O(1) JSAtom -> StringName cache (returns nullptr for Symbols).
    const godot::StringName *get_string_name(JSAtom atom);

    // Assigns a compact per-context uint32_t type_id for each distinct (class_name, script_id) pair.
    uint32_t get_or_assign_object_type_id(const godot::StringName &class_name, uint64_t script_id);

    struct ResolvedMemberEntry {
        const godot::StringName *member_name = nullptr;
        JSValue method_trampoline = JS_UNDEFINED; // non-owning view into method_trampoline_cache_
        bool is_method = false;
    };

    // Single-lookup O(1) uint64_t cache: key = (uint64_t(type_id) << 32) | uint64_t(atom).
    const ResolvedMemberEntry *find_resolved_member(uint32_t type_id, JSAtom atom) const;
    const ResolvedMemberEntry &cache_resolved_member(uint32_t type_id, JSAtom atom, const ResolvedMemberEntry &entry);
    void invalidate_resolved_members() { resolved_member_cache_.clear(); }

    // Cached shared method trampoline pool (0 allocation per method access, preserves fn === fn).
    JSValue get_or_create_method_trampoline(
        JSAtom atom,
        const godot::StringName &method_name,
        JSCFunctionMagic *magic_cb,
        JSCFunctionData *fallback_cb);
    const godot::StringName &get_cached_method_name(int slot_id) const;

    // Weak-view Godot Object wrapper identity cache (guarantees objA === objA).
    JSValue find_cached_object_wrapper(uint64_t object_id) const;
    void cache_object_wrapper(uint64_t object_id, JSValue js_obj);
    void erase_cached_object_wrapper(uint64_t object_id);

    // Custom class & exposed script storage.
    size_t add_custom_class_descriptor(const std::shared_ptr<CustomClassDescriptor> &desc);
    std::shared_ptr<CustomClassDescriptor> get_custom_class_descriptor(size_t idx) const;

    size_t add_exposed_script(const godot::Ref<godot::Script> &script);
    godot::Ref<godot::Script> get_exposed_script(size_t idx) const;

    // Context-scoped virtual module registry.
    void register_module_entry(const godot::String &name, RegisteredModuleEntry entry);
    bool unregister_module_entry(const godot::String &name);
    bool has_registered_module(const godot::String &name) const;
    const RegisteredModuleEntry *find_registered_module(const godot::String &name) const;

    void emit_error(const godot::Ref<godot::JSError> &err);
    void clear_owner_pointer() noexcept { owner_godot_obj_ = nullptr; }
    godot::JSContext *owner_godot_obj() const noexcept { return owner_godot_obj_; }

    void dispose();
    void finalize_dispose();

private:
    struct ObjectTypeKey {
        godot::StringName class_name;
        uint64_t script_id = 0;

        bool operator==(const ObjectTypeKey &o) const noexcept {
            return script_id == o.script_id && class_name == o.class_name;
        }
    };

    struct ObjectTypeKeyHash {
        size_t operator()(const ObjectTypeKey &k) const noexcept {
            size_t h1 = static_cast<size_t>(k.class_name.hash());
            size_t h2 = std::hash<uint64_t>{}(k.script_id);
            return h1 ^ (h2 * 0x9e3779b97f4a7c15ULL + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
        }
    };

    void init_intrinsics(uint32_t capabilities);
    void free_atom_cache();
    void free_method_trampoline_cache();

    godot::JSContext *owner_godot_obj_ = nullptr;
    std::shared_ptr<JSRuntimeImpl> rt_impl_;
    ::JSContext *raw_ctx_ = nullptr;
    HandleRegistry handle_registry_;
    uint32_t capabilities_;
    std::unordered_set<godot::StringName, StringNameHash> excluded_members_;
    std::unordered_map<godot::StringName, JSAtom, StringNameHash> atom_cache_;
    std::unordered_map<JSAtom, godot::StringName> atom_to_sn_cache_;
    std::unordered_map<JSAtom, JSValue> method_trampoline_cache_;
    std::vector<godot::StringName> cached_method_names_;
    std::unordered_map<ObjectTypeKey, uint32_t, ObjectTypeKeyHash> object_type_ids_;
    uint32_t next_object_type_id_ = 1;
    std::unordered_map<uint64_t, ResolvedMemberEntry> resolved_member_cache_;
    std::unordered_map<uint64_t, JSValue> object_wrapper_cache_;
    std::vector<std::shared_ptr<CustomClassDescriptor>> custom_classes_;
    std::vector<godot::Ref<godot::Script>> exposed_scripts_;
    std::vector<std::pair<godot::Signal, godot::Callable>> signal_connections_;
    std::unordered_map<std::string, RegisteredModuleEntry> registered_modules_;

    std::atomic<bool> dispose_requested_{false};
    bool finalized_ = false;
    bool int64_as_bigint_ = false;
    bool in_module_loader_ = false;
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
