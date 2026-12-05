#include "core/js_context.h"

#include <algorithm>
#include <quickjs-libc.h>
#include <godot_cpp/classes/class_db_singleton.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>

#include "builtins/builtin_types.h"
#include "host/console.h"
#include "host/timers.h"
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

JSContextImpl::JSContextImpl(
    godot::JSContext *owner_godot_obj,
    std::shared_ptr<JSRuntimeImpl> rt_impl,
    uint32_t capabilities)
    : owner_godot_obj_(owner_godot_obj),
      rt_impl_(std::move(rt_impl)),
      capabilities_(capabilities) {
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

void JSContextImpl::set_excluded_members(const godot::PackedStringArray &members) {
    excluded_members_.clear();
    for (int64_t i = 0; i < members.size(); ++i) {
        excluded_members_.insert(godot::StringName(members[i]));
    }
    invalidate_resolved_members();
}

JSAtom JSContextImpl::get_atom(const godot::StringName &name) {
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

const godot::StringName *JSContextImpl::get_string_name(JSAtom atom) {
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

uint32_t JSContextImpl::get_or_assign_object_type_id(const godot::StringName &class_name, uint64_t script_id) {
    ObjectTypeKey key{class_name, script_id};
    auto it = object_type_ids_.find(key);
    if (it != object_type_ids_.end()) {
        return it->second;
    }
    uint32_t id = next_object_type_id_++;
    object_type_ids_.emplace(std::move(key), id);
    return id;
}

const JSContextImpl::ResolvedMemberEntry *JSContextImpl::find_resolved_member(uint32_t type_id, JSAtom atom) const {
    uint64_t key = (static_cast<uint64_t>(type_id) << 32) | static_cast<uint64_t>(atom);
    auto it = resolved_member_cache_.find(key);
    return it != resolved_member_cache_.end() ? &it->second : nullptr;
}

const JSContextImpl::ResolvedMemberEntry &JSContextImpl::cache_resolved_member(
    uint32_t type_id,
    JSAtom atom,
    const ResolvedMemberEntry &entry) {
    uint64_t key = (static_cast<uint64_t>(type_id) << 32) | static_cast<uint64_t>(atom);
    auto [it, _] = resolved_member_cache_.insert_or_assign(key, entry);
    return it->second;
}

JSValue JSContextImpl::get_or_create_method_trampoline(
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

const godot::StringName &JSContextImpl::get_cached_method_name(int slot_id) const {
    static const godot::StringName kEmpty;
    if (slot_id < 0 || static_cast<size_t>(slot_id) >= cached_method_names_.size()) {
        return kEmpty;
    }
    return cached_method_names_[static_cast<size_t>(slot_id)];
}

void JSContextImpl::free_method_trampoline_cache() {
    if (!raw_ctx_) {
        method_trampoline_cache_.clear();
        cached_method_names_.clear();
        resolved_member_cache_.clear();
        object_type_ids_.clear();
        return;
    }
    for (auto &kv : method_trampoline_cache_) {
        JS_FreeValue(raw_ctx_, kv.second);
    }
    method_trampoline_cache_.clear();
    cached_method_names_.clear();
    resolved_member_cache_.clear();
    object_type_ids_.clear();
}

void JSContextImpl::free_atom_cache() {
    if (!raw_ctx_) {
        atom_cache_.clear();
        atom_to_sn_cache_.clear();
        return;
    }
    for (auto &kv : atom_cache_) {
        JS_FreeAtom(raw_ctx_, kv.second);
    }
    atom_cache_.clear();
    for (auto &kv : atom_to_sn_cache_) {
        JS_FreeAtom(raw_ctx_, kv.first);
    }
    atom_to_sn_cache_.clear();
}

JSValue JSContextImpl::find_cached_object_wrapper(uint64_t object_id) const {
    auto it = object_wrapper_cache_.find(object_id);
    return it != object_wrapper_cache_.end() ? it->second : JS_UNDEFINED;
}

void JSContextImpl::cache_object_wrapper(uint64_t object_id, JSValue js_obj) {
    object_wrapper_cache_[object_id] = js_obj;
}

void JSContextImpl::erase_cached_object_wrapper(uint64_t object_id) {
    object_wrapper_cache_.erase(object_id);
}

size_t JSContextImpl::add_custom_class_descriptor(const std::shared_ptr<CustomClassDescriptor> &desc) {
    custom_classes_.push_back(desc);
    return custom_classes_.size() - 1;
}

std::shared_ptr<CustomClassDescriptor> JSContextImpl::get_custom_class_descriptor(size_t idx) const {
    return idx < custom_classes_.size() ? custom_classes_[idx] : nullptr;
}

size_t JSContextImpl::add_exposed_script(const godot::Ref<godot::Script> &script) {
    exposed_scripts_.push_back(script);
    return exposed_scripts_.size() - 1;
}

godot::Ref<godot::Script> JSContextImpl::get_exposed_script(size_t idx) const {
    return idx < exposed_scripts_.size() ? exposed_scripts_[idx] : godot::Ref<godot::Script>();
}

void JSContextImpl::register_module_entry(const godot::String &name, RegisteredModuleEntry entry) {
    godot::CharString utf8 = name.utf8();
    registered_modules_[std::string(utf8.get_data(), static_cast<size_t>(utf8.length()))] = std::move(entry);
}

bool JSContextImpl::unregister_module_entry(const godot::String &name) {
    godot::CharString utf8 = name.utf8();
    return registered_modules_.erase(std::string(utf8.get_data(), static_cast<size_t>(utf8.length()))) > 0;
}

bool JSContextImpl::has_registered_module(const godot::String &name) const {
    godot::CharString utf8 = name.utf8();
    return registered_modules_.count(std::string(utf8.get_data(), static_cast<size_t>(utf8.length()))) > 0;
}

const RegisteredModuleEntry *JSContextImpl::find_registered_module(const godot::String &name) const {
    godot::CharString utf8 = name.utf8();
    auto it = registered_modules_.find(std::string(utf8.get_data(), static_cast<size_t>(utf8.length())));
    return it != registered_modules_.end() ? &it->second : nullptr;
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

    for (auto &[signal, callback] : signal_connections_) {
        if (signal.get_object() && signal.is_connected(callback)) {
            signal.disconnect(callback);
        }
    }
    signal_connections_.clear();
    object_wrapper_cache_.clear();
    registered_modules_.clear();
    custom_classes_.clear();
    exposed_scripts_.clear();

    if (raw_ctx_) {
        if (has_capability(godot::JSRuntime::CAP_OS)) {
            js_std_clear_context_handlers(raw_ctx_);
        }
        JS_SetContextOpaque(raw_ctx_, nullptr);
        free_method_trampoline_cache();
        handle_registry_.invalidate_all(raw_ctx_);
        free_atom_cache();
        JS_FreeContext(raw_ctx_);
        raw_ctx_ = nullptr;
    }

    if (rt_impl_) {
        rt_impl_->unregister_context(this);
    }
}

void JSContextImpl::track_signal_connection(const godot::Signal &signal, const godot::Callable &callback) {
    signal_connections_.emplace_back(signal, callback);
}

void JSContextImpl::untrack_signal_connection(const godot::Signal &signal, const godot::Callable &callback) {
    auto it = std::find(signal_connections_.begin(), signal_connections_.end(), std::pair{signal, callback});
    if (it != signal_connections_.end()) {
        signal_connections_.erase(it);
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
    if (impl_->in_module_loader()) {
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
    if (impl_->in_module_loader()) {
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
            JSAtom atom = impl_->get_atom(p_name);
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
        JSAtom atom = impl_->get_atom(p_name);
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
    JSAtom atom = impl_->get_atom(p_name);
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
    JSAtom atom = impl_->get_atom(p_name);
    int res = JS_DeleteProperty(raw_ctx, global_obj, atom, 0);
    JS_FreeValue(raw_ctx, global_obj);
    return res == 1;
}

Error JSContext::register_module(const String &p_module_name, const Dictionary &p_exports) {
    if (is_disposed() || !impl_->check_owner_thread()) return ERR_UNAVAILABLE;
    if (p_module_name.is_empty() || p_module_name == "os") return ERR_INVALID_PARAMETER;
    gdjs::RegisteredModuleEntry entry;
    entry.kind = gdjs::RegisteredModuleEntry::Kind::SYNTHETIC_DICT;
    entry.exports = p_exports;
    impl_->register_module_entry(p_module_name, std::move(entry));
    return OK;
}

Error JSContext::register_module_source(const String &p_module_name, const String &p_source_code) {
    if (is_disposed() || !impl_->check_owner_thread()) return ERR_UNAVAILABLE;
    if (p_module_name.is_empty() || p_module_name == "os") return ERR_INVALID_PARAMETER;
    gdjs::RegisteredModuleEntry entry;
    entry.kind = gdjs::RegisteredModuleEntry::Kind::SOURCE;
    entry.source_code = p_source_code;
    impl_->register_module_entry(p_module_name, std::move(entry));
    return OK;
}

Error JSContext::register_module_bytecode(
    const String &p_module_name,
    const PackedByteArray &p_bytecode,
    const Ref<JSBytecodeOptions> &p_options) {
    if (is_disposed() || !impl_->check_owner_thread()) return ERR_UNAVAILABLE;
    if (p_module_name.is_empty() || p_module_name == "os") return ERR_INVALID_PARAMETER;
    gdjs::RegisteredModuleEntry entry;
    entry.kind = gdjs::RegisteredModuleEntry::Kind::BYTECODE;
    entry.bytecode = p_bytecode;
    entry.bytecode_options = p_options;
    impl_->register_module_entry(p_module_name, std::move(entry));
    return OK;
}

bool JSContext::unregister_module(const String &p_module_name) {
    if (is_disposed() || !impl_->check_owner_thread()) return false;
    return impl_->unregister_module_entry(p_module_name);
}

bool JSContext::has_registered_module(const String &p_module_name) const {
    if (is_disposed()) return false;
    return impl_->has_registered_module(p_module_name);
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
    const StringName *name = impl->get_string_name(key);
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
        impl_->set_excluded_members(members);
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
