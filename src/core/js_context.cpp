#include "core/js_context.h"

#include <quickjs-libc.h>
#include <godot_cpp/classes/class_db_singleton.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>

#include "builtins/builtin_types.h"
#include "host/console.h"
#include "host/timers.h"
#include "interop/class_registry.h"
#include "interop/signal_connections.h"
#include "modules/module_registry.h"
#include "interop/js_class_builder.h"
#include "interop/marshaller.h"
#include "interop/object_wrapper.h"
#include "modules/js_module_loader.h"
#include "modules/synthetic_module.h"
#include "proxies/js_object.h"
#include "proxies/js_promise.h"

namespace {
void install_godot_namespace(::JSContext *ctx);
}

namespace gdjs {

struct JSContextImpl::Resources {
    ClassRegistry classes;
    ModuleRegistry modules;
    SignalConnections connections;
};

ClassRegistry &JSContextImpl::classes() noexcept { return resources_->classes; }
ModuleRegistry &JSContextImpl::modules() noexcept { return resources_->modules; }
SignalConnections &JSContextImpl::connections() noexcept { return resources_->connections; }

void JSContextImpl::accumulate_stats(ContextStats &stats) const {
    stats.handles += handle_registry_.count();
    stats.names += bindings_.cached_name_count();
    stats.members += bindings_.cached_member_count();
    stats.wrappers += bindings_.object_wrapper_count();
    stats.modules += resources_->modules.size();
    stats.connections += resources_->connections.size();
}

JSContextImpl::JSContextImpl(
    godot::JSContext *owner_godot_obj,
    std::shared_ptr<JSRuntimeImpl> rt_impl,
    uint32_t capabilities)
    : owner_godot_obj_(owner_godot_obj),
      rt_impl_(std::move(rt_impl)),
      capabilities_(capabilities),
      resources_(std::make_unique<Resources>()) {
    if (!rt_impl_ || rt_impl_->is_disposed() || !rt_impl_->raw_runtime()) {
        dispose_requested_.store(true, std::memory_order_release);
        finalized_ = true;
        return;
    }
    raw_ctx_ = JS_NewContextRaw(rt_impl_->raw_runtime());
    if (!raw_ctx_) {
        dispose_requested_.store(true, std::memory_order_release);
        finalized_ = true;
        return;
    }
    JS_SetContextOpaque(raw_ctx_, this);
    init_intrinsics(capabilities);
}

JSContextImpl::~JSContextImpl() {
    dispose();
}

void JSContextImpl::init_intrinsics(uint32_t capabilities) {
    JS_AddIntrinsicBaseObjects(raw_ctx_);
    bindings_.initialize(raw_ctx_);
    JS_AddIntrinsicEval(raw_ctx_);
    JS_AddIntrinsicJSON(raw_ctx_);
    JS_AddIntrinsicPromise(raw_ctx_);
    JS_AddIntrinsicMapSet(raw_ctx_);
    JS_AddIntrinsicProxy(raw_ctx_);
    if (has_capability(godot::JSRuntime::CAP_GODOT)) {
        install_godot_namespace(raw_ctx_);
    }

    if (capabilities & godot::JSRuntime::CAP_TYPED_ARRAYS) {
        JS_AddIntrinsicTypedArrays(raw_ctx_);
    }
    if (capabilities & godot::JSRuntime::CAP_REGEXP) {
        JS_AddIntrinsicRegExpCompiler(raw_ctx_);
        JS_AddIntrinsicRegExp(raw_ctx_);
    }
    if (capabilities & godot::JSRuntime::CAP_DATE) {
        JS_AddIntrinsicDate(raw_ctx_);
    }
    if (capabilities & godot::JSRuntime::CAP_BIGINT) {
        JS_AddIntrinsicBigInt(raw_ctx_);
    }
    if (capabilities & godot::JSRuntime::CAP_TIMERS) {
        rt_impl_->timer_manager().install_on_context(this);
    }
    if (capabilities & godot::JSRuntime::CAP_CONSOLE) {
        install_console(this);
    }
}

void JSContextImpl::emit_error(const godot::Ref<godot::JSError> &err) {
    if (owner_godot_obj_ && err.is_valid()) {
        owner_godot_obj_->emit_signal("error_occurred", err);
    }
}

void JSContextImpl::dispose() {
    if (dispose_requested_.exchange(true, std::memory_order_acq_rel)) {
        return;
    }
    if (rt_impl_) {
        if (auto self = weak_from_this().lock()) {
            rt_impl_->schedule_context_dispose(std::move(self));
            rt_impl_->flush_pending_disposals();
            return;
        }
    }
    finalize_dispose();
}

void JSContextImpl::finalize_dispose() {
    if (finalized_) {
        return;
    }
    if (rt_impl_ && !rt_impl_->thread_guard().is_owner_thread()) {
        ERR_PRINT("JSContextImpl::finalize_dispose called on non-owner thread; cannot safely free QuickJS context.");
        return;
    }
    dispose_requested_.store(true, std::memory_order_release);
    finalized_ = true;

    if (rt_impl_ && !rt_impl_->is_disposed()) {
        rt_impl_->timer_manager().cancel_context(this);
    }

    connections().disconnect_all();
    modules().clear();
    classes().clear();

    if (raw_ctx_) {
        if (has_capability(godot::JSRuntime::CAP_OS)) {
            js_std_clear_context_handlers(raw_ctx_);
        }
        JS_SetContextOpaque(raw_ctx_, nullptr);
        bindings_.clear();
        handle_registry_.invalidate_all(raw_ctx_);
        JS_FreeContext(raw_ctx_);
        raw_ctx_ = nullptr;
    }

    if (rt_impl_) {
        rt_impl_->unregister_context(this);
    }
}

} // namespace gdjs

namespace godot {

JSContext::JSContext() {
    init_internal(JSRuntime::create_exclusive(), JSRuntime::CAP_DEFAULT);
}

JSContext::JSContext(const Ref<JSRuntime> &p_runtime, uint32_t p_capabilities) {
    init_internal(p_runtime, p_capabilities);
}

void JSContext::init_internal(const Ref<JSRuntime> &p_runtime, uint32_t p_capabilities) {
    runtime_ref_ = p_runtime;
    if (runtime_ref_.is_valid() && runtime_ref_->impl()) {
        impl_ = std::make_shared<gdjs::JSContextImpl>(this, runtime_ref_->impl(), p_capabilities);
        runtime_ref_->impl()->register_context(impl_);
    }
}

JSContext::~JSContext() {
    if (impl_) {
        impl_->clear_owner_pointer();
        impl_->dispose();
    }
}

Ref<JSContext> JSContext::create_with_runtime(const Ref<JSRuntime> &p_runtime, uint32_t p_capabilities) {
    if (p_runtime.is_null() || p_runtime->is_disposed()) {
        ERR_PRINT("JSContext.create_with_runtime: Invalid or disposed JSRuntime.");
        return Ref<JSContext>();
    }
    if (!p_runtime->impl()->thread_guard().is_owner_thread() || p_runtime->impl()->is_exclusive()) {
        ERR_PRINT("JSContext.create_with_runtime requires a non-exclusive Runtime on its owner thread.");
        return Ref<JSContext>();
    }
    Ref<JSContext> ctx(memnew(JSContext(p_runtime, p_capabilities)));
    return ctx;
}

Ref<JSObject> JSContext::get_global_object() {
    if (is_disposed() || !impl_->check_owner_thread()) {
        return Ref<JSObject>();
    }
    ::JSContext *raw_ctx = impl_->raw_context();
    JSValue g = JS_GetGlobalObject(raw_ctx);
    Ref<JSObject> obj = JSObject::create(impl_, g);
    JS_FreeValue(raw_ctx, g);
    return obj;
}

bool JSContext::is_disposed() const { return !impl_ || impl_->is_disposed(); }
void JSContext::dispose() { if (impl_) impl_->dispose(); }
bool JSContext::get_int64_as_bigint() const { return impl_ ? impl_->int64_as_bigint() : false; }
void JSContext::set_int64_as_bigint(bool p_enabled) { if (impl_) impl_->set_int64_as_bigint(p_enabled); }

Variant JSContext::eval(const String &p_code, const String &p_filename) {
    if (is_disposed()) {
        Ref<JSError> err = JSError::create(JSError::INVALID_STATE, "JSContext is disposed", "InvalidStateError");
        emit_signal("error_occurred", err);
        return err;
    }
    if (!impl_->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSContext.eval called from non-owner thread", "ThreadError");
    }
    if (impl_->modules().loading()) {
        Ref<JSError> err = JSError::create(JSError::INVALID_STATE, "Re-entrant eval inside JSModuleLoader is prohibited", "InvalidStateError");
        emit_signal("error_occurred", err);
        return err;
    }

    ::JSContext *raw_ctx = impl_->raw_context();
    CharString code_utf8 = p_code.utf8();
    CharString file_utf8 = p_filename.utf8();

    JSValue val = JS_UNDEFINED;
    bool timed_out = false;
    Variant out;
    Ref<JSError> err;
    {
        gdjs::JSExecutionScope scope(impl_->runtime_impl(), true);
        val = JS_Eval(raw_ctx, code_utf8.get_data(), static_cast<size_t>(code_utf8.length()),
                      file_utf8.get_data(), JS_EVAL_TYPE_GLOBAL);
        timed_out = scope.did_time_out();
        if (JS_IsException(val)) {
            err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, timed_out);
        } else {
            const bool converted = gdjs::Marshaller::try_js_to_variant(impl_.get(), val, out);
            JS_FreeValue(raw_ctx, val);
            if (!converted || scope.did_time_out()) {
                err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
            }
        }
    }

    if (err.is_valid()) {
        if (err->get_code() == JSError::MEMORY_ERROR || err->get_code() == JSError::TIMEOUT_ERROR) {
            impl_->runtime_impl()->mark_tainted();
        }
        emit_signal("error_occurred", err);
        return err;
    }

    return out;
}

Variant JSContext::eval_module(const String &p_code, const String &p_module_name) {
    if (is_disposed()) {
        Ref<JSError> err = JSError::create(JSError::INVALID_STATE, "JSContext is disposed", "InvalidStateError");
        emit_signal("error_occurred", err);
        return err;
    }
    if (!impl_->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSContext.eval_module called from non-owner thread", "ThreadError");
    }
    if (impl_->modules().loading()) {
        Ref<JSError> err = JSError::create(JSError::INVALID_STATE, "Re-entrant eval_module inside JSModuleLoader is prohibited", "InvalidStateError");
        emit_signal("error_occurred", err);
        return err;
    }

    ::JSContext *raw_ctx = impl_->raw_context();
    CharString code_utf8 = p_code.utf8();
    CharString name_utf8 = p_module_name.utf8();

    JSValue compiled = JS_UNDEFINED;
    JSValue eval_res = JS_UNDEFINED;
    JSValue ns_obj = JS_UNDEFINED;
    bool timed_out = false;
    Ref<JSError> err;
    Variant result;

    {
        gdjs::JSExecutionScope scope(impl_->runtime_impl(), false);
        compiled = JS_Eval(raw_ctx, code_utf8.get_data(), static_cast<size_t>(code_utf8.length()),
                           name_utf8.get_data(), JS_EVAL_TYPE_MODULE | JS_EVAL_FLAG_COMPILE_ONLY);
        if (!JS_IsException(compiled)) {
            auto *mod_def = static_cast<JSModuleDef *>(JS_VALUE_GET_PTR(compiled));
            eval_res = JS_EvalFunction(raw_ctx, compiled);
            compiled = JS_UNDEFINED;
            if (!JS_IsException(eval_res)) {
                ns_obj = JS_GetModuleNamespace(raw_ctx, mod_def);
            }
        }
        const bool eval_failed = JS_IsException(compiled) || JS_IsException(eval_res) || JS_IsException(ns_obj);
        if (!eval_failed) {
            if (JS_PromiseState(raw_ctx, eval_res) == JS_PROMISE_PENDING) {
                JS_PromiseMarkAsHandled(raw_ctx, eval_res);
            }
            scope.drain_jobs();
        }
        timed_out = scope.did_time_out();
        if (eval_failed || timed_out) {
            err = gdjs::extract_js_error(raw_ctx, JSError::MODULE_ERROR, timed_out);
        } else if (is_disposed()) {
            err = JSError::create(JSError::INVALID_STATE, "JSContext was disposed during module evaluation", "InvalidStateError");
        } else if (JS_PromiseState(raw_ctx, eval_res) == JS_PROMISE_REJECTED) {
            JSValue reason = JS_PromiseResult(raw_ctx, eval_res);
            err = gdjs::js_value_to_error(raw_ctx, reason, JSError::RUNTIME_ERROR);
            JS_FreeValue(raw_ctx, reason);
        } else if (JS_PromiseState(raw_ctx, eval_res) == JS_PROMISE_PENDING) {
            result = JSPromise::create(impl_, eval_res, ns_obj);
        } else {
            result = JSObject::create(impl_, ns_obj);
        }
        JS_FreeValue(raw_ctx, compiled);
        JS_FreeValue(raw_ctx, eval_res);
        JS_FreeValue(raw_ctx, ns_obj);
    }

    if (err.is_valid()) {
        if (err->get_code() == JSError::MEMORY_ERROR || err->get_code() == JSError::TIMEOUT_ERROR) {
            impl_->runtime_impl()->mark_tainted();
        }
        emit_signal("error_occurred", err);
        return err;
    }

    return result;
}

Variant JSContext::eval_file(const String &p_path, bool p_as_module) {
    if (is_disposed() || !impl_->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSContext is disposed or wrong thread", "InvalidStateError");
    }
    auto loader_ref = impl_->runtime_impl()->get_module_loader();
    auto *loader = Object::cast_to<JSModuleLoader>(loader_ref.ptr());
    if (!loader) {
        Ref<JSError> err = JSError::create(JSError::SECURITY_ERROR, "eval_file requires a configured JSModuleLoader", "SecurityError");
        emit_signal("error_occurred", err);
        return err;
    }
    String resolved = loader->resolve_specifier("", p_path);
    if (resolved.is_empty()) {
        Ref<JSError> err = JSError::create(JSError::MODULE_ERROR, "Module path rejected: " + p_path, "ModuleError");
        emit_signal("error_occurred", err);
        return err;
    }
    Variant loaded = loader->load_module(resolved);
    if (loaded.get_type() == Variant::STRING) {
        return p_as_module ? eval_module(loaded, resolved) : eval(loaded, resolved);
    }
    if (loaded.get_type() == Variant::OBJECT) {
        Object *obj = loaded;
        if (auto *err = Object::cast_to<JSError>(obj)) {
            emit_signal("error_occurred", Ref<JSError>(err));
            return Ref<JSError>(err);
        }
    }
    Ref<JSError> err = JSError::create(JSError::MODULE_ERROR, "Failed to load script file: " + resolved, "ModuleError");
    emit_signal("error_occurred", err);
    return err;
}

Variant JSContext::compile_script(const String &p_code, const String &p_filename) {
    if (is_disposed() || !impl_->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSContext is disposed or wrong thread", "InvalidStateError");
    }
    return gdjs::compile_to_bytecode_package(impl_.get(), p_code, p_filename, false);
}

Variant JSContext::compile_module(const String &p_code, const String &p_module_name) {
    if (is_disposed() || !impl_->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSContext is disposed or wrong thread", "InvalidStateError");
    }
    return gdjs::compile_to_bytecode_package(impl_.get(), p_code, p_module_name, true);
}

PackedByteArray JSContext::sign_bytecode(const PackedByteArray &p_bytecode, const PackedByteArray &p_key) {
    return gdjs::sign_bytecode_package(p_bytecode, p_key);
}

Variant JSContext::eval_bytecode(const PackedByteArray &p_bytecode, const Ref<JSBytecodeOptions> &p_options) {
    if (is_disposed() || !impl_->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSContext is disposed or wrong thread", "InvalidStateError");
    }
    ::JSContext *raw_ctx = impl_->raw_context();
    JSValue obj = gdjs::load_bytecode_package(impl_.get(), p_bytecode, p_options, false);
    if (JS_IsException(obj)) {
        Ref<JSError> err = gdjs::extract_js_error(raw_ctx, JSError::SECURITY_ERROR, false);
        emit_signal("error_occurred", err);
        return err;
    }

    JSValue res = JS_UNDEFINED;
    bool timed_out = false;
    Variant out;
    Ref<JSError> err;
    {
        gdjs::JSExecutionScope scope(impl_->runtime_impl(), true);
        res = JS_EvalFunction(raw_ctx, obj);
        timed_out = scope.did_time_out();
        if (JS_IsException(res)) {
            err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, timed_out);
        } else {
            const bool converted = gdjs::Marshaller::try_js_to_variant(impl_.get(), res, out);
            JS_FreeValue(raw_ctx, res);
            if (!converted || scope.did_time_out()) {
                err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
            }
        }
    }
    if (err.is_valid()) {
        if (err->get_code() == JSError::MEMORY_ERROR || err->get_code() == JSError::TIMEOUT_ERROR) {
            impl_->runtime_impl()->mark_tainted();
        }
        emit_signal("error_occurred", err);
        return err;
    }
    return out;
}

bool JSContext::set_global(const StringName &p_name, const Variant &p_value) {
    if (is_disposed() || !impl_->check_owner_thread()) {
        return false;
    }
    ::JSContext *raw_ctx = impl_->raw_context();
    int res = -1;
    Ref<JSError> err;
    {
        gdjs::JSExecutionScope scope(impl_->runtime_impl(), true);
        JSValue js_val = gdjs::Marshaller::variant_to_js(impl_.get(), p_value);
        if (JS_IsException(js_val)) {
            err = gdjs::extract_js_error(raw_ctx, JSError::SECURITY_ERROR, scope.did_time_out());
        } else {
            JSValue global_obj = JS_GetGlobalObject(raw_ctx);
            JSAtom atom = impl_->bindings().get_atom(p_name);
            res = JS_SetProperty(raw_ctx, global_obj, atom, js_val);
            JS_FreeValue(raw_ctx, global_obj);
            if (res < 0) {
                err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
            }
        }
    }
    if (err.is_valid()) {
        emit_signal("error_occurred", err);
        return false;
    }
    return res >= 0;
}

Variant JSContext::get_global(const StringName &p_name) {
    if (is_disposed() || !impl_->check_owner_thread()) {
        return JSError::create(JSError::INVALID_STATE, "JSContext is disposed or accessed from wrong thread", "InvalidStateError");
    }
    ::JSContext *raw_ctx = impl_->raw_context();
    Variant out;
    Ref<JSError> err;
    {
        gdjs::JSExecutionScope scope(impl_->runtime_impl(), true);
        JSValue global_obj = JS_GetGlobalObject(raw_ctx);
        JSAtom atom = impl_->bindings().get_atom(p_name);
        JSValue val = JS_GetProperty(raw_ctx, global_obj, atom);
        JS_FreeValue(raw_ctx, global_obj);
        if (JS_IsException(val)) {
            err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
        } else {
            const bool converted = gdjs::Marshaller::try_js_to_variant(impl_.get(), val, out);
            JS_FreeValue(raw_ctx, val);
            if (!converted || scope.did_time_out()) {
                err = gdjs::extract_js_error(raw_ctx, JSError::RUNTIME_ERROR, scope.did_time_out());
            }
        }
    }
    if (err.is_valid()) {
        if (err->get_code() == JSError::MEMORY_ERROR || err->get_code() == JSError::TIMEOUT_ERROR) {
            impl_->runtime_impl()->mark_tainted();
        }
        emit_signal("error_occurred", err);
        return err;
    }
    return out;
}

bool JSContext::has_global(const StringName &p_name) {
    if (is_disposed() || !impl_->check_owner_thread()) {
        return false;
    }
    ::JSContext *raw_ctx = impl_->raw_context();
    JSValue global_obj = JS_GetGlobalObject(raw_ctx);
    JSAtom atom = impl_->bindings().get_atom(p_name);
    int res = JS_HasProperty(raw_ctx, global_obj, atom);
    JS_FreeValue(raw_ctx, global_obj);
    return res == 1;
}

bool JSContext::delete_global(const StringName &p_name) {
    if (is_disposed() || !impl_->check_owner_thread()) {
        return false;
    }
    ::JSContext *raw_ctx = impl_->raw_context();
    JSValue global_obj = JS_GetGlobalObject(raw_ctx);
    JSAtom atom = impl_->bindings().get_atom(p_name);
    int res = JS_DeleteProperty(raw_ctx, global_obj, atom, 0);
    JS_FreeValue(raw_ctx, global_obj);
    return res == 1;
}

Error JSContext::register_module(const String &p_module_name, const Dictionary &p_exports) {
    if (is_disposed() || !impl_->check_owner_thread()) return ERR_UNAVAILABLE;
    return impl_->modules().register_module(p_module_name, p_exports);
}

Error JSContext::register_module_source(const String &p_module_name, const String &p_source_code) {
    if (is_disposed() || !impl_->check_owner_thread()) return ERR_UNAVAILABLE;
    return impl_->modules().register_module_source(p_module_name, p_source_code);
}

Error JSContext::register_module_bytecode(
    const String &p_module_name,
    const PackedByteArray &p_bytecode,
    const Ref<JSBytecodeOptions> &p_options) {
    if (is_disposed() || !impl_->check_owner_thread()) return ERR_UNAVAILABLE;
    return impl_->modules().register_module_bytecode(p_module_name, p_bytecode, p_options);
}

bool JSContext::unregister_module(const String &p_module_name) {
    if (is_disposed() || !impl_->check_owner_thread()) return false;
    return impl_->modules().erase(p_module_name);
}

bool JSContext::has_registered_module(const String &p_module_name) const {
    if (is_disposed() || !impl_->check_owner_thread()) return false;
    return impl_->modules().contains(p_module_name);
}

Error JSContext::register_builtin_types(const PackedStringArray &p_type_names) {
    if (is_disposed() || !impl_->check_owner_thread()) return ERR_UNAVAILABLE;
    Error err = OK;
    for (int64_t i = 0; i < p_type_names.size(); ++i) {
        if (!gdjs::builtins::install_builtin_type(impl_.get(), p_type_names[i])) {
            err = ERR_INVALID_PARAMETER;
        }
    }
    return err;
}

void JSContext::register_all_builtin_types() {
    if (is_disposed() || !impl_->check_owner_thread()) return;
    gdjs::builtins::install_all_builtin_types(impl_.get());
}

Error JSContext::expose_script_class(
    const StringName &p_js_class_name,
    const Ref<Script> &p_script) {
    return gdjs::expose_script_class_in_context(impl_.get(), p_js_class_name, p_script);
}

Ref<JSClassBuilder> JSContext::define_class(const StringName &p_js_class_name, bool p_register_as_global) {
    return JSClassBuilder::create(impl_, p_js_class_name, p_register_as_global);
}

namespace {

JSValue engine_class_ctor_cb(
    ::JSContext *ctx,
    JSValueConst new_target,
    int /*argc*/,
    JSValueConst * /*argv*/,
    int /*magic*/,
    JSValue *func_data) {
    auto *ctx_impl = static_cast<gdjs::JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_ThrowInternalError(ctx, "JSContext is disposed");
    }
    if (JS_IsUndefined(new_target)) {
        return JS_ThrowTypeError(ctx, "Engine class constructor requires 'new'");
    }
    const char *cname = JS_ToCString(ctx, func_data[0]);
    if (!cname) {
        return JS_ThrowInternalError(ctx, "Invalid engine class name");
    }
    StringName engine_class(String::utf8(cname));
    JS_FreeCString(ctx, cname);

    ClassDBSingleton *cdb = ClassDBSingleton::get_singleton();
    if (!cdb || !cdb->can_instantiate(engine_class)) {
        return JS_ThrowTypeError(ctx, "Godot engine class cannot be instantiated");
    }
    Variant inst = cdb->instantiate(engine_class);
    if (inst.get_type() != Variant::OBJECT) {
        return JS_ThrowInternalError(ctx, "ClassDB.instantiate failed");
    }
    Object *obj = inst;
    if (!obj) {
        return JS_ThrowInternalError(ctx, "ClassDB.instantiate returned null");
    }

    JSValue proto = JS_GetPropertyStr(ctx, new_target, "prototype");
    JSValue wrapped = gdjs::wrap_godot_object(ctx_impl, obj, proto);
    JS_FreeValue(ctx, proto);
    return wrapped;
}

JSValue get_godot_binding(::JSContext *ctx, JSValueConst, int argc, JSValueConst *args) {
    if (argc < 2 || !JS_IsString(args[1])) {
        return JS_UNDEFINED;
    }
    JSValue stored = JS_GetPropertyValue(ctx, args[0], JS_DupValue(ctx, args[1]));
    if (!JS_IsUndefined(stored)) {
        return stored;
    }

    auto *impl = static_cast<gdjs::JSContextImpl *>(JS_GetContextOpaque(ctx));
    JSAtom key = JS_ValueToAtom(ctx, args[1]);
    const StringName *name = impl->bindings().get_string_name(key);
    if (!name) {
        JS_FreeAtom(ctx, key);
        return JS_UNDEFINED;
    }

    auto *class_db = ClassDBSingleton::get_singleton();
    auto *engine = Engine::get_singleton();
    JSValue binding = JS_UNDEFINED;
    if (engine->has_singleton(*name)) {
        binding = gdjs::wrap_godot_object(impl, engine->get_singleton(*name));
    } else if (class_db->can_instantiate(*name)) {
        binding = JS_NewCFunctionData(ctx, &engine_class_ctor_cb, 0, 0, 1, &args[1]);
        if (!JS_IsException(binding)) {
            JSValue proto = JS_NewObject(ctx);
            JS_SetConstructorBit(ctx, binding, true);
            JS_SetConstructor(ctx, binding, proto);
            JS_FreeValue(ctx, proto);
        }
    }
    if (!JS_IsUndefined(binding) && !JS_IsException(binding)) {
        JS_DefinePropertyValue(ctx, args[0], key, JS_DupValue(ctx, binding), JS_PROP_ENUMERABLE);
    }
    JS_FreeAtom(ctx, key);
    return binding;
}

} // namespace
} // namespace godot

namespace {

void install_godot_namespace(::JSContext *ctx) {
    JSValue target = JS_NewObjectProto(ctx, JS_NULL);
    JSValue handler = JS_NewObject(ctx);
    JS_SetPropertyStr(ctx, handler, "get", JS_NewCFunction(ctx, godot::get_godot_binding, "get", 3));
    JSValue proxy = JS_NewProxy(ctx, target, handler);
    JS_FreeValue(ctx, handler);
    JS_FreeValue(ctx, target);
    JSValue global = JS_GetGlobalObject(ctx);
    JS_SetPropertyStr(ctx, global, "Godot", proxy);
    JS_FreeValue(ctx, global);
}

} // namespace

namespace godot {

void JSContext::set_excluded_members(const PackedStringArray &members) {
    if (!is_disposed() && impl_->check_owner_thread()) {
        impl_->bindings().set_excluded_members(members);
    }
}

void JSContext::_bind_methods() {
    ClassDB::bind_static_method("JSContext", D_METHOD("create_with_runtime", "runtime", "capabilities"),
                                &JSContext::create_with_runtime, DEFVAL(static_cast<uint32_t>(JSRuntime::CAP_DEFAULT)));

    ClassDB::bind_method(D_METHOD("get_runtime"), &JSContext::get_runtime);
    ClassDB::bind_method(D_METHOD("get_global_object"), &JSContext::get_global_object);
    ClassDB::bind_method(D_METHOD("is_disposed"), &JSContext::is_disposed);
    ClassDB::bind_method(D_METHOD("dispose"), &JSContext::dispose);

    ClassDB::bind_method(D_METHOD("get_int64_as_bigint"), &JSContext::get_int64_as_bigint);
    ClassDB::bind_method(D_METHOD("set_int64_as_bigint", "enabled"), &JSContext::set_int64_as_bigint);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "int64_as_bigint"), "set_int64_as_bigint", "get_int64_as_bigint");

    ClassDB::bind_method(D_METHOD("eval", "code", "filename"), &JSContext::eval, DEFVAL("<eval>"));
    ClassDB::bind_method(D_METHOD("eval_module", "code", "module_name"), &JSContext::eval_module);
    ClassDB::bind_method(D_METHOD("eval_file", "path", "as_module"), &JSContext::eval_file, DEFVAL(true));
    ClassDB::bind_method(D_METHOD("compile_script", "code", "filename"), &JSContext::compile_script, DEFVAL("<script>"));
    ClassDB::bind_method(D_METHOD("compile_module", "code", "module_name"), &JSContext::compile_module);
    ClassDB::bind_method(D_METHOD("sign_bytecode", "bytecode", "key"), &JSContext::sign_bytecode);
    ClassDB::bind_method(D_METHOD("eval_bytecode", "bytecode", "options"), &JSContext::eval_bytecode, DEFVAL(Ref<JSBytecodeOptions>()));

    ClassDB::bind_method(D_METHOD("set_global", "name", "value"), &JSContext::set_global);
    ClassDB::bind_method(D_METHOD("get_global", "name"), &JSContext::get_global);
    ClassDB::bind_method(D_METHOD("has_global", "name"), &JSContext::has_global);
    ClassDB::bind_method(D_METHOD("delete_global", "name"), &JSContext::delete_global);

    ClassDB::bind_method(D_METHOD("register_module", "module_name", "exports"), &JSContext::register_module);
    ClassDB::bind_method(D_METHOD("register_module_source", "module_name", "source_code"), &JSContext::register_module_source);
    ClassDB::bind_method(D_METHOD("register_module_bytecode", "module_name", "bytecode", "options"),
                         &JSContext::register_module_bytecode, DEFVAL(Ref<JSBytecodeOptions>()));
    ClassDB::bind_method(D_METHOD("unregister_module", "module_name"), &JSContext::unregister_module);
    ClassDB::bind_method(D_METHOD("has_registered_module", "module_name"), &JSContext::has_registered_module);

    ClassDB::bind_method(D_METHOD("register_builtin_types", "type_names"), &JSContext::register_builtin_types);
    ClassDB::bind_method(D_METHOD("register_all_builtin_types"), &JSContext::register_all_builtin_types);
    ClassDB::bind_method(D_METHOD("expose_script_class", "js_class_name", "script"),
                         &JSContext::expose_script_class);
    ClassDB::bind_method(D_METHOD("set_excluded_members", "members"), &JSContext::set_excluded_members);
    ClassDB::bind_method(D_METHOD("define_class", "js_class_name", "register_as_global"),
                         &JSContext::define_class, DEFVAL(true));

}

} // namespace godot
