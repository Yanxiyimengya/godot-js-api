#include "interop/object_bindings.h"

namespace gdjs {

void ObjectBindings::initialize(::JSContext *ctx) {
    raw_ctx_ = ctx;
    // Capture the intrinsic before any user script can replace Reflect.get.
    JSValue global = JS_GetGlobalObject(ctx);
    JSValue reflect = JS_GetPropertyStr(ctx, global, "Reflect");
    JS_FreeValue(ctx, global);
    if (!JS_IsException(reflect)) {
        reflect_get_ = JS_GetPropertyStr(ctx, reflect, "get");
        JS_FreeValue(ctx, reflect);
    }
}

JSValue ObjectBindings::read_prototype(JSValueConst proto, JSAtom key, JSValueConst receiver) const {
    JSValue name = JS_AtomToValue(raw_ctx_, key);
    if (JS_IsException(name)) return JS_EXCEPTION;
    JSValue args[] = {proto, name, receiver};
    JSValue value = JS_Call(raw_ctx_, reflect_get_, JS_UNDEFINED, 3, args);
    JS_FreeValue(raw_ctx_, name);
    return value;
}

void ObjectBindings::clear() {
    if (!raw_ctx_) return;
    object_wrapper_cache_.clear();
    invalidate_resolved_members();
    free_method_trampoline_cache();
    free_atom_cache();
    JS_FreeValue(raw_ctx_, reflect_get_);
    reflect_get_ = JS_UNDEFINED;
    raw_ctx_ = nullptr;
}

void ObjectBindings::set_excluded_members(const godot::PackedStringArray &members) {
    excluded_members_.clear();
    for (int64_t i = 0; i < members.size(); ++i) {
        excluded_members_.insert(godot::StringName(members[i]));
    }
    invalidate_resolved_members();
}

JSAtom ObjectBindings::get_atom(const godot::StringName &name) {
    auto it = atom_cache_.find(name);
    if (it != atom_cache_.end()) {
        return it->second;
    }
    godot::CharString utf8 = godot::String(name).utf8();
    JSAtom atom = JS_NewAtomLen(raw_ctx_, utf8.get_data(), static_cast<size_t>(utf8.length()));
    atom_cache_.emplace(name, atom);
    if (atom_to_sn_cache_.find(atom) == atom_to_sn_cache_.end()) {
        atom_to_sn_cache_.emplace(JS_DupAtom(raw_ctx_, atom), name);
    }
    return atom;
}

const godot::StringName *ObjectBindings::get_string_name(JSAtom atom) {
    auto it = atom_to_sn_cache_.find(atom);
    if (it != atom_to_sn_cache_.end()) {
        return &it->second;
    }

    // Check if atom is a Symbol (never cache symbols).
    JSValue atom_val = JS_AtomToValue(raw_ctx_, atom);
    bool is_sym = JS_IsSymbol(atom_val);
    JS_FreeValue(raw_ctx_, atom_val);
    if (is_sym) {
        return nullptr;
    }

    const char *cstr = JS_AtomToCString(raw_ctx_, atom);
    if (!cstr) {
        return nullptr;
    }
    godot::StringName sn(godot::String::utf8(cstr));
    JS_FreeCString(raw_ctx_, cstr);

    JSAtom dup_atom = JS_DupAtom(raw_ctx_, atom);
    auto [inserted_it, _] = atom_to_sn_cache_.emplace(dup_atom, std::move(sn));
    return &inserted_it->second;
}

uint32_t ObjectBindings::get_or_assign_object_type_id(const godot::StringName &class_name, uint64_t script_id) {
    ObjectTypeKey key{class_name, script_id};
    auto it = object_type_ids_.find(key);
    if (it != object_type_ids_.end()) {
        return it->second;
    }
    uint32_t id = next_object_type_id_++;
    object_type_ids_.emplace(std::move(key), id);
    return id;
}

const ObjectBindings::ResolvedMemberEntry &ObjectBindings::cache_resolved_member(
    uint32_t type_id,
    JSAtom atom,
    const ResolvedMemberEntry &entry) {
    uint64_t key = (static_cast<uint64_t>(type_id) << 32) | static_cast<uint64_t>(atom);
    auto [it, _] = resolved_member_cache_.insert_or_assign(key, entry);
    last_member_ = &*it;
    return it->second;
}

JSValue ObjectBindings::get_or_create_method_trampoline(
    JSAtom atom,
    const godot::StringName &method_name,
    JSCFunctionMagic *magic_cb,
    JSCFunctionData *fallback_cb) {
    auto it = method_trampoline_cache_.find(atom);
    if (it != method_trampoline_cache_.end()) {
        return it->second; // borrowed reference; caller calls JS_DupValue when returning to JS
    }

    JSValue fn = JS_UNDEFINED;
    if (cached_method_names_.size() < 32767) {
        int slot_id = static_cast<int>(cached_method_names_.size());
        cached_method_names_.push_back(method_name);
        godot::CharString name_utf8 = godot::String(method_name).utf8();
        fn = JS_NewCFunctionMagic(raw_ctx_, magic_cb, name_utf8.get_data(), 0, JS_CFUNC_generic_magic, slot_id);
    } else {
        JSValue name_val = JS_AtomToString(raw_ctx_, atom);
        fn = JS_NewCFunctionData(raw_ctx_, fallback_cb, 0, 0, 1, &name_val);
        JS_FreeValue(raw_ctx_, name_val);
    }

    if (JS_IsException(fn)) {
        return fn;
    }

    method_trampoline_cache_.emplace(atom, fn);
    return fn;
}

const godot::StringName &ObjectBindings::get_cached_method_name(int slot_id) const {
    static const godot::StringName kEmpty;
    if (slot_id < 0 || static_cast<size_t>(slot_id) >= cached_method_names_.size()) {
        return kEmpty;
    }
    return cached_method_names_[static_cast<size_t>(slot_id)];
}

void ObjectBindings::free_method_trampoline_cache() {
    for (auto &kv : method_trampoline_cache_) {
        JS_FreeValue(raw_ctx_, kv.second);
    }
    method_trampoline_cache_.clear();
    cached_method_names_.clear();
    object_type_ids_.clear();
}

void ObjectBindings::free_atom_cache() {
    for (auto &kv : atom_cache_) {
        JS_FreeAtom(raw_ctx_, kv.second);
    }
    atom_cache_.clear();
    for (auto &kv : atom_to_sn_cache_) {
        JS_FreeAtom(raw_ctx_, kv.first);
    }
    atom_to_sn_cache_.clear();
}

JSValue ObjectBindings::find_cached_object_wrapper(uint64_t object_id) const {
    auto it = object_wrapper_cache_.find(object_id);
    return it != object_wrapper_cache_.end() ? it->second : JS_UNDEFINED;
}

void ObjectBindings::cache_object_wrapper(uint64_t object_id, JSValue js_obj) {
    object_wrapper_cache_[object_id] = js_obj;
}

void ObjectBindings::erase_cached_object_wrapper(uint64_t object_id) {
    object_wrapper_cache_.erase(object_id);
}

} // namespace gdjs
