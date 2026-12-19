#include "interop/js_class_builder.h"
#include "interop/class_registry.h"

#include <unordered_map>
#include <godot_cpp/classes/class_db_singleton.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/marshaller.h"
#include "interop/object_wrapper.h"
#include "proxies/js_function.h"

namespace gdjs {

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

namespace {

struct CustomInstanceOpaque {
    godot::Variant state;
    std::shared_ptr<CustomClassDescriptor> descriptor;
};

void custom_class_finalizer(::JSRuntime *rt, JSValue val) {
    auto *rt_impl = static_cast<JSRuntimeImpl *>(JS_GetRuntimeOpaque(rt));
    if (!rt_impl) {
        return;
    }
    auto *opaque = static_cast<CustomInstanceOpaque *>(JS_GetOpaque(val, rt_impl->class_ids().custom_class));
    if (!opaque) {
        return;
    }
    // Queue Variant state for deferred release outside QuickJS GC!
    if (opaque->state.get_type() != godot::Variant::NIL) {
        rt_impl->deferred_queue().enqueue_variant(std::move(opaque->state));
    }
    opaque->~CustomInstanceOpaque();
    js_free_rt(rt, opaque);
}

JSValue custom_class_ctor_cb(
    ::JSContext *ctx,
    JSValueConst new_target,
    int argc,
    JSValueConst *argv,
    int /*magic*/,
    JSValue *func_data) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    if (JS_IsUndefined(new_target)) {
        return JS_ThrowTypeError(ctx, "Class constructor cannot be invoked without 'new'");
    }

    int64_t desc_idx = -1;
    JS_ToInt64(ctx, &desc_idx, func_data[0]);
    auto desc = ctx_impl->classes().descriptor(static_cast<size_t>(desc_idx));
    if (!desc) {
        return JS_ThrowInternalError(ctx, "Invalid custom class descriptor");
    }

    godot::Variant state;
    if (desc->constructor.is_valid()) {
        godot::Array gd_args;
        if (gd_args.resize(argc) != godot::OK) {
            return JS_ThrowOutOfMemory(ctx);
        }
        for (int i = 0; i < argc; ++i) {
            godot::Variant arg;
            if (!Marshaller::try_js_to_variant(ctx_impl, argv[i], arg)) {
                return JS_EXCEPTION;
            }
            gd_args[i] = arg;
        }
        state = desc->constructor.call(gd_args);
        if (state.get_type() == godot::Variant::OBJECT) {
            godot::Object *obj = state;
            if (auto *err = godot::Object::cast_to<godot::JSError>(obj)) {
                godot::CharString msg = err->get_message().utf8();
                return JS_ThrowInternalError(ctx, "%s", msg.get_data());
            }
        }
    }

    JSValue proto = JS_GetPropertyStr(ctx, new_target, "prototype");
    if (JS_IsException(proto)) {
        return JS_EXCEPTION;
    }
    auto *rt_impl = ctx_impl->runtime_impl().get();
    JSValue instance = JS_NewObjectProtoClass(ctx, proto, rt_impl->class_ids().custom_class);
    JS_FreeValue(ctx, proto);
    if (JS_IsException(instance)) {
        return JS_EXCEPTION;
    }

    void *mem = js_malloc(ctx, sizeof(CustomInstanceOpaque));
    if (!mem) {
        JS_FreeValue(ctx, instance);
        return JS_ThrowOutOfMemory(ctx);
    }
    auto *opaque = new (mem) CustomInstanceOpaque{std::move(state), desc};
    JS_SetOpaque(instance, opaque);
    return instance;
}

JSValue custom_class_method_cb(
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
    auto *rt_impl = ctx_impl->runtime_impl().get();
    auto *opaque = static_cast<CustomInstanceOpaque *>(JS_GetOpaque(this_val, rt_impl->class_ids().custom_class));
    if (!opaque || !opaque->descriptor) {
        return JS_ThrowTypeError(ctx, "Method called on incompatible receiver");
    }

    const char *mname = JS_ToCString(ctx, func_data[0]);
    if (!mname) {
        return JS_ThrowInternalError(ctx, "Missing method name");
    }
    godot::StringName method_sn(godot::String::utf8(mname));
    JS_FreeCString(ctx, mname);

    auto it = opaque->descriptor->methods.find(method_sn);
    if (it == opaque->descriptor->methods.end() || !it->second.is_valid()) {
        return JS_ThrowTypeError(ctx, "Method not found");
    }

    godot::Array gd_args;
    if (gd_args.resize(argc) != godot::OK) {
        return JS_ThrowOutOfMemory(ctx);
    }
    for (int i = 0; i < argc; ++i) {
        godot::Variant arg;
        if (!Marshaller::try_js_to_variant(ctx_impl, argv[i], arg)) {
            return JS_EXCEPTION;
        }
        gd_args[i] = arg;
    }
    godot::Variant ret = it->second.call(opaque->state, gd_args);
    return Marshaller::variant_to_js(ctx_impl, ret);
}

JSValue custom_class_getter_cb(
    ::JSContext *ctx,
    JSValueConst this_val,
    int /*argc*/,
    JSValueConst * /*argv*/,
    int /*magic*/,
    JSValue *func_data) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    auto *rt_impl = ctx_impl->runtime_impl().get();
    auto *opaque = static_cast<CustomInstanceOpaque *>(JS_GetOpaque(this_val, rt_impl->class_ids().custom_class));
    if (!opaque || !opaque->descriptor) {
        return JS_ThrowTypeError(ctx, "Getter called on incompatible receiver");
    }

    const char *pname = JS_ToCString(ctx, func_data[0]);
    if (!pname) {
        return JS_UNDEFINED;
    }
    godot::StringName prop_sn(godot::String::utf8(pname));
    JS_FreeCString(ctx, pname);

    auto it = opaque->descriptor->properties.find(prop_sn);
    if (it == opaque->descriptor->properties.end() || !it->second.getter.is_valid()) {
        return JS_UNDEFINED;
    }
    godot::Variant ret = it->second.getter.call(opaque->state);
    return Marshaller::variant_to_js(ctx_impl, ret);
}

JSValue custom_class_setter_cb(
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
    auto *rt_impl = ctx_impl->runtime_impl().get();
    auto *opaque = static_cast<CustomInstanceOpaque *>(JS_GetOpaque(this_val, rt_impl->class_ids().custom_class));
    if (!opaque || !opaque->descriptor) {
        return JS_ThrowTypeError(ctx, "Setter called on incompatible receiver");
    }

    const char *pname = JS_ToCString(ctx, func_data[0]);
    if (!pname) {
        return JS_UNDEFINED;
    }
    godot::StringName prop_sn(godot::String::utf8(pname));
    JS_FreeCString(ctx, pname);

    auto it = opaque->descriptor->properties.find(prop_sn);
    if (it == opaque->descriptor->properties.end() || !it->second.setter.is_valid()) {
        return JS_ThrowTypeError(ctx, "Property is read-only");
    }
    godot::Variant new_val;
    if (argc > 0 && !Marshaller::try_js_to_variant(ctx_impl, argv[0], new_val)) {
        return JS_EXCEPTION;
    }
    it->second.setter.call(opaque->state, new_val);
    return JS_UNDEFINED;
}

JSValue custom_class_static_method_cb(
    ::JSContext *ctx,
    JSValueConst /*this_val*/,
    int argc,
    JSValueConst *argv,
    int /*magic*/,
    JSValue *func_data) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    int64_t desc_idx = -1;
    JS_ToInt64(ctx, &desc_idx, func_data[0]);
    auto desc = ctx_impl->classes().descriptor(static_cast<size_t>(desc_idx));
    if (!desc) {
        return JS_ThrowInternalError(ctx, "Invalid custom class descriptor");
    }
    const char *mname = JS_ToCString(ctx, func_data[1]);
    if (!mname) {
        return JS_UNDEFINED;
    }
    godot::StringName method_sn(godot::String::utf8(mname));
    JS_FreeCString(ctx, mname);

    auto it = desc->static_methods.find(method_sn);
    if (it == desc->static_methods.end() || !it->second.is_valid()) {
        return JS_ThrowTypeError(ctx, "Static method not found");
    }
    godot::Array gd_args;
    if (gd_args.resize(argc) != godot::OK) {
        return JS_ThrowOutOfMemory(ctx);
    }
    for (int i = 0; i < argc; ++i) {
        godot::Variant arg;
        if (!Marshaller::try_js_to_variant(ctx_impl, argv[i], arg)) {
            return JS_EXCEPTION;
        }
        gd_args[i] = arg;
    }
    godot::Variant ret = it->second.call(gd_args);
    return Marshaller::variant_to_js(ctx_impl, ret);
}

// Track A: Script class constructor trampoline
JSValue script_class_ctor_cb(
    ::JSContext *ctx,
    JSValueConst new_target,
    int argc,
    JSValueConst *argv,
    int /*magic*/,
    JSValue *func_data) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    if (JS_IsUndefined(new_target)) {
        return JS_ThrowTypeError(ctx, "Script class constructor requires 'new'");
    }

    int64_t script_idx = -1;
    JS_ToInt64(ctx, &script_idx, func_data[0]);
    godot::Ref<godot::Script> script = ctx_impl->classes().script(static_cast<size_t>(script_idx));
    if (script.is_null()) {
        return JS_ThrowInternalError(ctx, "Exposed Script is no longer valid");
    }

    godot::Array gd_args;
    if (gd_args.resize(argc) != godot::OK) {
        return JS_ThrowOutOfMemory(ctx);
    }
    for (int i = 0; i < argc; ++i) {
        godot::Variant arg;
        if (!Marshaller::try_js_to_variant(ctx_impl, argv[i], arg)) {
            return JS_EXCEPTION;
        }
        gd_args[i] = arg;
    }

    godot::Variant instance_var = script->callv("new", gd_args);
    if (instance_var.get_type() != godot::Variant::OBJECT) {
        return JS_ThrowInternalError(ctx, "Failed to instantiate GDScript class");
    }
    godot::Object *obj = instance_var;
    if (!obj) {
        return JS_ThrowInternalError(ctx, "GDScript constructor returned null");
    }

    JSValue proto = JS_GetPropertyStr(ctx, new_target, "prototype");
    JSValue wrapped = wrap_godot_object(ctx_impl, obj, proto);
    JS_FreeValue(ctx, proto);
    return wrapped;
}

} // namespace

void register_custom_class_on_runtime(::JSRuntime *raw_rt, const RuntimeClassIDs &ids) {
    JSClassDef def{};
    def.class_name = "GodotCustomClass";
    def.finalizer = &custom_class_finalizer;
    JS_NewClass(raw_rt, ids.custom_class, &def);
}

godot::Error expose_script_class_in_context(
    JSContextImpl *ctx_impl,
    const godot::StringName &js_class_name,
    const godot::Ref<godot::Script> &script) {
    if (!ctx_impl || ctx_impl->is_disposed() || !ctx_impl->check_owner_thread()) {
        return godot::ERR_UNAVAILABLE;
    }
    if (script.is_null() || js_class_name.is_empty()) {
        return godot::ERR_INVALID_PARAMETER;
    }

    // Enforce B3: Only RefCounted-derived scripts can be instantiated from JS!
    godot::StringName base_type = script->get_instance_base_type();
    godot::ClassDBSingleton *cdb = godot::ClassDBSingleton::get_singleton();
    bool is_ref_counted = (base_type == godot::StringName("RefCounted")) ||
                          (cdb && cdb->is_parent_class(base_type, godot::StringName("RefCounted")));
    if (!is_ref_counted) {
        ERR_PRINT("JSContext.expose_script_class: Only scripts inheriting from RefCounted can be exposed for JS instantiation.");
        return godot::ERR_INVALID_PARAMETER;
    }

    ::JSContext *raw_ctx = ctx_impl->raw_context();
    size_t idx = ctx_impl->classes().add_script(script);
    JSValue idx_val = JS_NewInt64(raw_ctx, static_cast<int64_t>(idx));

    JSValue proto = JS_NewObject(raw_ctx);
    JSValue ctor = JS_NewCFunctionData(raw_ctx, &script_class_ctor_cb, 0, 0, 1, &idx_val);
    JS_FreeValue(raw_ctx, idx_val);
    JS_SetConstructorBit(raw_ctx, ctor, true);
    JS_SetConstructor(raw_ctx, ctor, proto);

    // Expose script constants on constructor.
    godot::Dictionary constants = script->get_script_constant_map();
    godot::Array ckeys = constants.keys();
    for (int64_t i = 0; i < ckeys.size(); ++i) {
        godot::String cname = ckeys[i];
        if (cname.begins_with("_")) {
            continue;
        }
        JSValue cval = Marshaller::variant_to_js(ctx_impl, constants[ckeys[i]]);
        if (!JS_IsException(cval)) {
            JSAtom catom = ctx_impl->bindings().get_atom(godot::StringName(cname));
            JS_DefinePropertyValue(raw_ctx, ctor, catom, cval, JS_PROP_ENUMERABLE);
        } else {
            JSValue ignored = JS_GetException(raw_ctx);
            JS_FreeValue(raw_ctx, ignored);
        }
    }

    JSValue global = JS_GetGlobalObject(raw_ctx);
    JSAtom class_atom = ctx_impl->bindings().get_atom(js_class_name);
    JS_SetProperty(raw_ctx, global, class_atom, ctor);
    JS_FreeValue(raw_ctx, global);
    JS_FreeValue(raw_ctx, proto);
    return godot::OK;
}

} // namespace gdjs

namespace godot {

Ref<JSClassBuilder> JSClassBuilder::create(
    const std::shared_ptr<gdjs::JSContextImpl> &p_ctx_impl,
    const StringName &p_class_name,
    bool p_register_as_global) {
    Ref<JSClassBuilder> b;
    b.instantiate();
    b->ctx_impl_weak_ = p_ctx_impl;
    b->descriptor_ = std::make_shared<gdjs::CustomClassDescriptor>();
    b->descriptor_->class_name = p_class_name;
    b->register_as_global_ = p_register_as_global;
    return b;
}

Ref<JSClassBuilder> JSClassBuilder::set_constructor(const Callable &p_ctor) {
    if (descriptor_ && !built_) {
        descriptor_->constructor = p_ctor;
    }
    return Ref<JSClassBuilder>(this);
}

Ref<JSClassBuilder> JSClassBuilder::add_method(const StringName &p_name, const Callable &p_callback) {
    if (descriptor_ && !built_ && !p_name.is_empty()) {
        descriptor_->methods[p_name] = p_callback;
    }
    return Ref<JSClassBuilder>(this);
}

Ref<JSClassBuilder> JSClassBuilder::add_property(
    const StringName &p_name,
    const Callable &p_getter,
    const Callable &p_setter) {
    if (descriptor_ && !built_ && !p_name.is_empty()) {
        descriptor_->properties[p_name] = gdjs::CustomPropertyDef{p_getter, p_setter};
    }
    return Ref<JSClassBuilder>(this);
}

Ref<JSClassBuilder> JSClassBuilder::add_static_method(const StringName &p_name, const Callable &p_callback) {
    if (descriptor_ && !built_ && !p_name.is_empty()) {
        descriptor_->static_methods[p_name] = p_callback;
    }
    return Ref<JSClassBuilder>(this);
}

Ref<JSClassBuilder> JSClassBuilder::add_constant(const StringName &p_name, const Variant &p_value) {
    if (descriptor_ && !built_ && !p_name.is_empty()) {
        descriptor_->constants[p_name] = p_value;
    }
    return Ref<JSClassBuilder>(this);
}

Variant JSClassBuilder::build() {
    auto ctx_impl = ctx_impl_weak_.lock();
    if (!ctx_impl || ctx_impl->is_disposed() || !ctx_impl->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSContext is disposed or accessed from wrong thread", "InvalidStateError");
    }
    if (built_ || !descriptor_) {
        return JSError::create(JSError::INVALID_STATE, "JSClassBuilder has already been built", "InvalidStateError");
    }
    built_ = true;

    ::JSContext *raw_ctx = ctx_impl->raw_context();
    size_t desc_idx = ctx_impl->classes().add_descriptor(descriptor_);
    JSValue idx_val = JS_NewInt64(raw_ctx, static_cast<int64_t>(desc_idx));

    JSValue proto = JS_NewObject(raw_ctx);

    // Bind instance methods
    for (const auto &kv : descriptor_->methods) {
        JSAtom atom = ctx_impl->bindings().get_atom(kv.first);
        JSValue name_val = JS_AtomToString(raw_ctx, atom);
        JSValue fn = JS_NewCFunctionData(raw_ctx, &gdjs::custom_class_method_cb, 0, 0, 1, &name_val);
        JS_FreeValue(raw_ctx, name_val);
        JS_DefinePropertyValue(raw_ctx, proto, atom, fn, JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE);
    }

    // Bind instance getter/setter properties
    for (const auto &kv : descriptor_->properties) {
        JSAtom atom = ctx_impl->bindings().get_atom(kv.first);
        JSValue name_val = JS_AtomToString(raw_ctx, atom);
        JSValue getter = kv.second.getter.is_valid()
                             ? JS_NewCFunctionData(raw_ctx, &gdjs::custom_class_getter_cb, 0, 0, 1, &name_val)
                             : JS_UNDEFINED;
        JSValue setter = kv.second.setter.is_valid()
                             ? JS_NewCFunctionData(raw_ctx, &gdjs::custom_class_setter_cb, 1, 0, 1, &name_val)
                             : JS_UNDEFINED;
        JS_FreeValue(raw_ctx, name_val);
        int flags = JS_PROP_ENUMERABLE | JS_PROP_CONFIGURABLE;
        if (!JS_IsUndefined(getter)) flags |= JS_PROP_HAS_GET;
        if (!JS_IsUndefined(setter)) flags |= JS_PROP_HAS_SET;
        JS_DefineProperty(raw_ctx, proto, atom, JS_UNDEFINED, getter, setter, flags);
        JS_FreeValue(raw_ctx, getter);
        JS_FreeValue(raw_ctx, setter);
    }

    JSValue ctor = JS_NewCFunctionData(raw_ctx, &gdjs::custom_class_ctor_cb, 0, 0, 1, &idx_val);
    JS_SetConstructorBit(raw_ctx, ctor, true);
    JS_SetConstructor(raw_ctx, ctor, proto);

    // Bind static methods
    for (const auto &kv : descriptor_->static_methods) {
        JSAtom atom = ctx_impl->bindings().get_atom(kv.first);
        JSValue data[2] = {idx_val, JS_AtomToString(raw_ctx, atom)};
        JSValue fn = JS_NewCFunctionData(raw_ctx, &gdjs::custom_class_static_method_cb, 0, 0, 2, data);
        JS_FreeValue(raw_ctx, data[1]);
        JS_DefinePropertyValue(raw_ctx, ctor, atom, fn, JS_PROP_WRITABLE | JS_PROP_CONFIGURABLE);
    }

    // Bind static constants
    for (const auto &kv : descriptor_->constants) {
        JSAtom atom = ctx_impl->bindings().get_atom(kv.first);
        JSValue cval = gdjs::Marshaller::variant_to_js(ctx_impl.get(), kv.second);
        if (!JS_IsException(cval)) {
            JS_DefinePropertyValue(raw_ctx, ctor, atom, cval, JS_PROP_ENUMERABLE);
        } else {
            JSValue ignored = JS_GetException(raw_ctx);
            JS_FreeValue(raw_ctx, ignored);
        }
    }

    JS_FreeValue(raw_ctx, idx_val);
    JS_FreeValue(raw_ctx, proto);

    Ref<JSFunction> ctor_fn = JSFunction::create(ctx_impl, ctor);

    if (register_as_global_ && !descriptor_->class_name.is_empty()) {
        JSValue global = JS_GetGlobalObject(raw_ctx);
        JSAtom class_atom = ctx_impl->bindings().get_atom(descriptor_->class_name);
        JS_SetProperty(raw_ctx, global, class_atom, ctor); // takes ownership of ctor
        JS_FreeValue(raw_ctx, global);
    } else {
        JS_FreeValue(raw_ctx, ctor);
    }

    return ctor_fn;
}

void JSClassBuilder::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_constructor", "ctor"), &JSClassBuilder::set_constructor);
    ClassDB::bind_method(D_METHOD("add_method", "name", "callback"), &JSClassBuilder::add_method);
    ClassDB::bind_method(D_METHOD("add_property", "name", "getter", "setter"), &JSClassBuilder::add_property, DEFVAL(Callable()));
    ClassDB::bind_method(D_METHOD("add_static_method", "name", "callback"), &JSClassBuilder::add_static_method);
    ClassDB::bind_method(D_METHOD("add_constant", "name", "value"), &JSClassBuilder::add_constant);
    ClassDB::bind_method(D_METHOD("build"), &JSClassBuilder::build);
}

} // namespace godot
