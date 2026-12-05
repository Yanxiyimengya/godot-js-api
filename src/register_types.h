#pragma once

#include <godot_cpp/core/class_db.hpp>

namespace godot {

void initialize_godot_js_runtime_module(ModuleInitializationLevel p_level);
void uninitialize_godot_js_runtime_module(ModuleInitializationLevel p_level);

} // namespace godot
