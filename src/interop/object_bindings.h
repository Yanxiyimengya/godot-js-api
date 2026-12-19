#pragma once

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <quickjs.h>

namespace gdjs {

struct StringNameHash {
    size_t operator()(const godot::StringName &sn) const noexcept {
        return static_cast<size_t>(sn.hash());
    }
};

// Per-context state. All cached names and method functions belong to this context.
class ObjectBindings {
public:
    ObjectBindings() = default;
    ObjectBindings(const ObjectBindings &) = delete;
    ObjectBindings &operator=(const ObjectBindings &) = delete;
    void initialize(::JSContext *ctx);
    void clear();
    JSValue read_prototype(JSValueConst proto, JSAtom key, JSValueConst receiver) const;

    size_t cached_name_count() const noexcept { return atom_to_sn_cache_.size(); }
    size_t cached_member_count() const noexcept { return resolved_member_cache_.size(); }
    size_t object_wrapper_count() const noexcept { return object_wrapper_cache_.size(); }
    bool is_member_excluded(const godot::StringName &name) const { return !excluded_members_.empty() && excluded_members_.contains(name); }
    void set_excluded_members(const godot::PackedStringArray &members);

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
    const ResolvedMemberEntry *find_resolved_member(uint32_t type_id, JSAtom atom) const {
        const uint64_t key = (uint64_t(type_id) << 32) | atom;
        if (last_member_ && last_member_->first == key) return &last_member_->second;
        auto it = resolved_member_cache_.find(key);
        if (it == resolved_member_cache_.end()) return nullptr;
        last_member_ = &*it;
        return &it->second;
    }
    const ResolvedMemberEntry &cache_resolved_member(uint32_t type_id, JSAtom atom, const ResolvedMemberEntry &entry);
    void invalidate_resolved_members() {
        last_member_ = nullptr;
        resolved_member_cache_.clear();
    }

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

    void free_atom_cache();
    void free_method_trampoline_cache();

    ::JSContext *raw_ctx_ = nullptr;
    JSValue reflect_get_ = JS_UNDEFINED;
    std::unordered_set<godot::StringName, StringNameHash> excluded_members_;
    std::unordered_map<godot::StringName, JSAtom, StringNameHash> atom_cache_;
    std::unordered_map<JSAtom, godot::StringName> atom_to_sn_cache_;
    std::unordered_map<JSAtom, JSValue> method_trampoline_cache_;
    std::vector<godot::StringName> cached_method_names_;
    std::unordered_map<ObjectTypeKey, uint32_t, ObjectTypeKeyHash> object_type_ids_;
    uint32_t next_object_type_id_ = 1;
    std::unordered_map<uint64_t, ResolvedMemberEntry> resolved_member_cache_;
    // Map node addresses survive rehash. Invalidation clears this borrowed pointer first.
    mutable const decltype(resolved_member_cache_)::value_type *last_member_ = nullptr;
    std::unordered_map<uint64_t, JSValue> object_wrapper_cache_;
};

} // namespace gdjs
