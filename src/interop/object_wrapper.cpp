#include "interop/object_wrapper.h"

#include <vector>

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/object.hpp>

#include "core/js_context.h"
#include "core/js_runtime.h"
#include "interop/marshaller.h"

namespace gdjs {

namespace {

struct GodotObjectOpaque {
    uint64_t object_id = 0;
    uint64_t cached_script_id = 0;
    uint32_t type_id = 0;
    godot::StringName cached_class_name;
    godot::Ref<godot::RefCounted> strong_ref;
    bool has_custom_proto = false;
    std::weak_ptr<JSContextImpl> ctx_impl_weak;
};

void godot_object_finalizer(::JSRuntime *rt, JSValue val) {
    auto *rt_impl = static_cast<JSRuntimeImpl *>(JS_GetRuntimeOpaque(rt));
    if (!rt_impl) {
        return;
    }
    auto *opaque = static_cast<GodotObjectOpaque *>(JS_GetOpaque(val, rt_impl->class_ids().godot_object));
    if (!opaque) {
        return;
    }

    if (auto ctx_impl = opaque->ctx_impl_weak.lock()) {
        ctx_impl->bindings().erase_cached_object_wrapper(opaque->object_id);
    }

    // Never release Ref<RefCounted> directly inside QuickJS GC finalizer (prevents GC reentrancy).
    if (opaque->strong_ref.is_valid()) {
        rt_impl->deferred_queue().enqueue_godot_ref(std::move(opaque->strong_ref));
    }

    opaque->~GodotObjectOpaque();
    js_free_rt(rt, opaque);
}

godot::Object *validate_live_object(::JSContext *ctx, GodotObjectOpaque *opaque) {
    if (!opaque || opaque->object_id == 0) {
        JS_ThrowReferenceError(ctx, "Invalid Godot Object wrapper");
        return nullptr;
    }
    godot::Object *obj = godot::ObjectDB::get_instance(opaque->object_id);
    if (!obj) {
        JS_ThrowReferenceError(ctx, "Underlying Godot Object (ID: %llu) has been freed",
                               static_cast<unsigned long long>(opaque->object_id));
        return nullptr;
    }
    return obj;
}

void refresh_script_identity(JSContextImpl *ctx_impl, GodotObjectOpaque &opaque, godot::Object &obj) {
    godot::Variant script_value = obj.get_script();
    godot::Object *script = script_value.get_type() == godot::Variant::OBJECT ? static_cast<godot::Object *>(script_value) : nullptr;
    const uint64_t script_id = script ? script->get_instance_id() : 0;
    if (opaque.type_id == 0 || opaque.cached_script_id != script_id) {
        opaque.cached_script_id = script_id;
        opaque.type_id = ctx_impl->bindings().get_or_assign_object_type_id(opaque.cached_class_name, script_id);
    }
}

JSValue dispatch_method(::JSContext *ctx, JSContextImpl *ctx_impl, godot::Object &object,
                        const godot::StringName &method_name, const godot::Variant **args, int argc) {
    godot::Variant target(&object);
    godot::Variant ret;
    GDExtensionCallError call_err{};
    target.callp(method_name, args, argc, ret, call_err);

    if (call_err.error != GDEXTENSION_CALL_OK) {
        return JS_ThrowTypeError(ctx, "Godot method '%s' call failed (error %d)",
                                 godot::String(method_name).utf8().get_data(),
                                 static_cast<int>(call_err.error));
    }

    return Marshaller::variant_to_js(ctx_impl, ret);
}

// The method name is copied before any reentrant call can grow the slot table.
JSValue invoke_godot_method_fast(
    ::JSContext *ctx,
    JSContextImpl *ctx_impl,
    JSValueConst this_val,
    godot::StringName method_name,
    int argc,
    JSValueConst *argv) {
    auto *rt_impl = ctx_impl->runtime_impl().get();
    auto *opaque = static_cast<GodotObjectOpaque *>(JS_GetOpaque(this_val, rt_impl->class_ids().godot_object));
    godot::Object *obj = validate_live_object(ctx, opaque);
    if (!obj) {
        return JS_EXCEPTION;
    }

    if (ctx_impl->bindings().is_member_excluded(method_name)) {
        return JS_ThrowTypeError(ctx, "Access denied to Godot method '%s'",
                                 godot::String(method_name).utf8().get_data());
    }

    // Getters need neither Variant storage nor argument conversion.
    if (argc == 0) return dispatch_method(ctx, ctx_impl, *obj, method_name, nullptr, 0);

    constexpr int kInlineArgs = 8;
    godot::Variant inline_args[kInlineArgs];
    const godot::Variant *inline_ptrs[kInlineArgs];
    std::vector<godot::Variant> heap_args;
    std::vector<const godot::Variant *> heap_ptrs;

    godot::Variant *args_buf = inline_args;
    const godot::Variant **ptrs_buf = inline_ptrs;
    if (argc > kInlineArgs) {
        heap_args.resize(static_cast<size_t>(argc));
        heap_ptrs.resize(static_cast<size_t>(argc));
        args_buf = heap_args.data();
        ptrs_buf = heap_ptrs.data();
    }

    for (int i = 0; i < argc; ++i) {
        if (!Marshaller::try_js_to_variant(ctx_impl, argv[i], args_buf[i])) {
            return JS_EXCEPTION;
        }
        ptrs_buf[i] = &args_buf[i];
    }

    if (ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    obj = validate_live_object(ctx, opaque);
    if (!obj) {
        return JS_EXCEPTION;
    }
    if (ctx_impl->bindings().is_member_excluded(method_name)) {
        return JS_ThrowTypeError(ctx, "Access denied to Godot method '%s'", godot::String(method_name).utf8().get_data());
    }
    return dispatch_method(ctx, ctx_impl, *obj, method_name, ptrs_buf, argc);
}

// Primary fast trampoline: O(1) slot lookup via QuickJS magic integer (no CFunctionData closure).
JSValue js_godot_object_method_trampoline_magic(
    ::JSContext *ctx,
    JSValueConst this_val,
    int argc,
    JSValueConst *argv,
    int magic) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    const godot::StringName &method_name = ctx_impl->bindings().get_cached_method_name(magic);
    return invoke_godot_method_fast(ctx, ctx_impl, this_val, method_name, argc, argv);
}

// Fallback trampoline if > 32767 distinct method names are ever accessed in one context.
JSValue js_godot_object_method_trampoline_fallback(
    ::JSContext *ctx,
    JSValueConst this_val,
    int argc,
    JSValueConst *argv,
    int /*magic*/,
    JSValue *func_data) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    size_t len = 0;
    const char *method_cstr = JS_ToCStringLen(ctx, &len, func_data[0]);
    if (!method_cstr) {
        return JS_ThrowInternalError(ctx, "Invalid method name");
    }
    godot::StringName method_name(godot::String::utf8(method_cstr, static_cast<int64_t>(len)));
    JS_FreeCString(ctx, method_cstr);
    return invoke_godot_method_fast(ctx, ctx_impl, this_val, method_name, argc, argv);
}

JSValue lookup_prototype_property(::JSContext *ctx, const ObjectBindings &bindings,
                                      JSValueConst obj_val, JSAtom atom, JSValueConst receiver, bool *r_found) {
    *r_found = false;
    JSValue proto = JS_GetPrototype(ctx, obj_val);
    if (JS_IsException(proto)) {
        *r_found = true;
        return proto;
    }
    if (JS_IsObject(proto)) {
        int has_property = JS_HasProperty(ctx, proto, atom);
        if (has_property < 0) {
            JS_FreeValue(ctx, proto);
            *r_found = true;
            return JS_EXCEPTION;
        }
        if (has_property == 1) {
            JSValue proto_val = bindings.read_prototype(proto, atom, receiver);
            JS_FreeValue(ctx, proto);
            *r_found = true;
            return proto_val;
        }
    }
    JS_FreeValue(ctx, proto);
    return JS_UNDEFINED;
}

JSValue read_godot_member(JSContextImpl *context, godot::Object *object, const godot::StringName &member) {
    godot::Variant value = object->get(member);
    if (value.get_type() == godot::Variant::NIL && object->has_signal(member)) {
        value = godot::Signal(object, member);
    }
    return Marshaller::variant_to_js(context, value);
}

// Recheck script identity before using cached methods.
JSValue godot_object_exotic_get(
    ::JSContext *ctx,
    JSValueConst obj_val,
    JSAtom atom,
    JSValueConst receiver) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    auto *rt_impl = ctx_impl->runtime_impl().get();
    auto *opaque = static_cast<GodotObjectOpaque *>(JS_GetOpaque(obj_val, rt_impl->class_ids().godot_object));
    if (!opaque) {
        return JS_UNDEFINED;
    }

    godot::Object *obj = validate_live_object(ctx, opaque);
    if (!obj) {
        return JS_EXCEPTION;
    }
    auto &bindings = ctx_impl->bindings();
    // A shared Godot type may have many mutable JS prototypes. Resolve those first.
    if (opaque->has_custom_proto) {
        const auto *name = bindings.get_string_name(atom);
        if (name && bindings.is_member_excluded(*name)) return JS_UNDEFINED;
        bool found = false;
        JSValue value = lookup_prototype_property(ctx, bindings, obj_val, atom, receiver, &found);
        if (found) return value;
        // A proxy trap may re-enter Godot, dispose the context or replace the script.
        if (ctx_impl->is_disposed()) return JS_ThrowInternalError(ctx, "JSContext is disposed");
        obj = validate_live_object(ctx, opaque);
        if (!obj) return JS_EXCEPTION;
    }

    // A previously non-method name can become a method when a script changes.
    // Ask only about that name. Never cache a value or skip the live-object check.
    const auto *resolved = bindings.find_resolved_member(opaque->type_id, atom);
    if (resolved && !resolved->is_method) {
        const auto *name = resolved->member_name;
        if (!godot::internal::gdextension_interface_object_has_script_method(obj->_owner, name->_native_ptr())) {
            return read_godot_member(ctx_impl, obj, *name);
        }
    }

    refresh_script_identity(ctx_impl, *opaque, *obj);
    resolved = bindings.find_resolved_member(opaque->type_id, atom);
    if (resolved && resolved->is_method) return JS_DupValue(ctx, resolved->method_trampoline);

    const auto *member_ptr = bindings.get_string_name(atom);
    if (!member_ptr || bindings.is_member_excluded(*member_ptr)) {
        return JS_UNDEFINED;
    }

    const godot::StringName &member = *member_ptr;
    ObjectBindings::ResolvedMemberEntry entry;
    entry.member_name = member_ptr;
    entry.is_method = obj->has_method(member);
    if (entry.is_method) {
        entry.method_trampoline = bindings.get_or_create_method_trampoline(
            atom, member, &js_godot_object_method_trampoline_magic, &js_godot_object_method_trampoline_fallback);
        if (JS_IsException(entry.method_trampoline)) {
            return JS_EXCEPTION;
        }
    }

    const auto &stored = bindings.cache_resolved_member(opaque->type_id, atom, entry);
    if (stored.is_method) {
        return JS_DupValue(ctx, stored.method_trampoline);
    }
    return read_godot_member(ctx_impl, obj, *stored.member_name);
}

int godot_object_exotic_set(
    ::JSContext *ctx,
    JSValueConst obj_val,
    JSAtom atom,
    JSValueConst value,
    JSValueConst /*receiver*/,
    int /*flags*/) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        JS_ThrowInternalError(ctx, "JSContext is disposed");
        return -1;
    }
    auto *rt_impl = ctx_impl->runtime_impl().get();
    auto *opaque = static_cast<GodotObjectOpaque *>(JS_GetOpaque(obj_val, rt_impl->class_ids().godot_object));
    godot::Object *obj = validate_live_object(ctx, opaque);
    if (!obj) {
        return -1;
    }

    const godot::StringName *member_ptr = ctx_impl->bindings().get_string_name(atom);
    if (!member_ptr) {
        return 0;
    }
    const godot::StringName &member = *member_ptr;
    if (ctx_impl->bindings().is_member_excluded(member)) {
        JS_ThrowTypeError(ctx, "Write access denied to Godot property '%s'", godot::String(member).utf8().get_data());
        return -1;
    }

    godot::Variant gd_val;
    if (!Marshaller::try_js_to_variant(ctx_impl, value, gd_val)) {
        return -1;
    }
    // Primitive conversion cannot run a getter or call back into Godot.
    // Revalidate after object conversion, which can run arbitrary user code.
    if (JS_IsObject(value)) {
        if (ctx_impl->is_disposed()) {
            JS_ThrowInternalError(ctx, "JSContext is disposed");
            return -1;
        }
        obj = validate_live_object(ctx, opaque);
        if (!obj) {
            return -1;
        }
        if (ctx_impl->bindings().is_member_excluded(member)) {
            JS_ThrowTypeError(ctx, "Write access denied to Godot property '%s'", godot::String(member).utf8().get_data());
            return -1;
        }
    }
    obj->set(member, gd_val);
    return 1;
}

static JSClassExoticMethods g_godot_object_exotic = {
    nullptr, // get_own_property
    nullptr, // get_own_property_names
    nullptr, // delete_property
    nullptr, // define_own_property
    nullptr, // has_property
    &godot_object_exotic_get,
    &godot_object_exotic_set,
};

} // namespace

void register_object_wrapper_class_on_runtime(::JSRuntime *raw_rt, const RuntimeClassIDs &ids) {
    JSClassDef def{};
    def.class_name = "GodotObject";
    def.finalizer = &godot_object_finalizer;
    def.exotic = &g_godot_object_exotic;
    JS_NewClass(raw_rt, ids.godot_object, &def);
}

JSValue wrap_godot_object(JSContextImpl *ctx_impl, godot::Object *obj, JSValueConst custom_proto) {
    ::JSContext *raw_ctx = ctx_impl->raw_context();
    if (!obj) {
        return JS_NULL;
    }

    uint64_t obj_id = obj->get_instance_id();

    JSValue cached = ctx_impl->bindings().find_cached_object_wrapper(obj_id);
    if (!JS_IsUndefined(cached)) {
        return JS_DupValue(raw_ctx, cached);
    }

    auto *rt_impl = ctx_impl->runtime_impl().get();
    bool has_custom_proto = !JS_IsUndefined(custom_proto) && JS_IsObject(custom_proto);
    JSValue js_obj = has_custom_proto
                         ? JS_NewObjectProtoClass(raw_ctx, custom_proto, rt_impl->class_ids().godot_object)
                         : JS_NewObjectClass(raw_ctx, rt_impl->class_ids().godot_object);
    if (JS_IsException(js_obj)) {
        return js_obj;
    }

    void *mem = js_malloc(raw_ctx, sizeof(GodotObjectOpaque));
    if (!mem) {
        JS_FreeValue(raw_ctx, js_obj);
        return JS_ThrowOutOfMemory(raw_ctx);
    }

    auto *opaque = new (mem) GodotObjectOpaque();
    opaque->object_id = obj_id;
    opaque->cached_class_name = godot::StringName(obj->get_class());
    opaque->has_custom_proto = has_custom_proto;
    opaque->ctx_impl_weak = ctx_impl->weak_from_this();

    refresh_script_identity(ctx_impl, *opaque, *obj);

    if (auto *rc = godot::Object::cast_to<godot::RefCounted>(obj)) {
        opaque->strong_ref = godot::Ref<godot::RefCounted>(rc);
    }

    JS_SetOpaque(js_obj, opaque);
    ctx_impl->bindings().cache_object_wrapper(obj_id, js_obj);
    return js_obj;
}

bool try_unwrap_godot_object(JSContextImpl *ctx_impl, JSValueConst val, godot::Object **r_obj) {
    if (!JS_IsObject(val)) {
        return false;
    }
    auto *rt_impl = ctx_impl->runtime_impl().get();
    auto *opaque = static_cast<GodotObjectOpaque *>(JS_GetOpaque(val, rt_impl->class_ids().godot_object));
    if (!opaque) {
        return false;
    }
    if (r_obj) {
        *r_obj = godot::ObjectDB::get_instance(opaque->object_id);
    }
    return true;
}

} // namespace gdjs
