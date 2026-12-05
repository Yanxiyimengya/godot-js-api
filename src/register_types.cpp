#include "register_types.h"

#include <gdextension_interface.h>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_saver.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "core/js_context.h"
#include "core/js_error.h"
#include "core/js_runtime.h"
#include "interop/js_class_builder.h"
#include "modules/js_module_loader.h"
#include "proxies/js_function.h"
#include "proxies/js_object.h"
#include "proxies/js_promise.h"
#include "resource/js_resource_format.h"
#include "resource/js_script_resource.h"

namespace godot {

namespace {
Ref<JSResourceFormatLoader> g_js_resource_loader;
Ref<JSResourceFormatSaver> g_js_resource_saver;
} // namespace

void initialize_godot_js_runtime_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    GDREGISTER_CLASS(JSError);
    GDREGISTER_CLASS(JSBytecodeOptions);
    GDREGISTER_CLASS(JSModuleLoader);
    GDREGISTER_CLASS(JSResourceModuleLoader);
    GDREGISTER_CLASS(JSMemoryModuleLoader);
    GDREGISTER_CLASS(JSObject);
    GDREGISTER_CLASS(JSFunction);
    GDREGISTER_CLASS(JSPromise);
    GDREGISTER_CLASS(JSClassBuilder);
    GDREGISTER_CLASS(JSRuntime);
    GDREGISTER_CLASS(JSContext);
    GDREGISTER_CLASS(JSScriptResource);
    GDREGISTER_CLASS(JSResourceFormatLoader);
    GDREGISTER_CLASS(JSResourceFormatSaver);

    g_js_resource_loader.instantiate();
    g_js_resource_saver.instantiate();
    if (ResourceLoader::get_singleton()) {
        ResourceLoader::get_singleton()->add_resource_format_loader(g_js_resource_loader);
    }
    if (ResourceSaver::get_singleton()) {
        ResourceSaver::get_singleton()->add_resource_format_saver(g_js_resource_saver);
    }
}

void uninitialize_godot_js_runtime_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    if (ResourceLoader::get_singleton() && g_js_resource_loader.is_valid()) {
        ResourceLoader::get_singleton()->remove_resource_format_loader(g_js_resource_loader);
    }
    if (ResourceSaver::get_singleton() && g_js_resource_saver.is_valid()) {
        ResourceSaver::get_singleton()->remove_resource_format_saver(g_js_resource_saver);
    }
    g_js_resource_loader.unref();
    g_js_resource_saver.unref();
}

} // namespace godot

extern "C" {

GDExtensionBool GDE_EXPORT gdjs_library_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization *r_initialization) {
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    init_obj.register_initializer(godot::initialize_godot_js_runtime_module);
    init_obj.register_terminator(godot::uninitialize_godot_js_runtime_module);
    init_obj.set_minimum_library_initialization_level(godot::MODULE_INITIALIZATION_LEVEL_SCENE);

    return init_obj.init();
}

} // extern "C"
