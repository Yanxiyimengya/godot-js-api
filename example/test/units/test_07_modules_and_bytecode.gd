extends JSTestUnit

class CustomVirtualLoader extends JSModuleLoader:
	var sources: Dictionary = {}

	func _resolve_specifier(base_name: String, specifier: String) -> String:
		if specifier.begins_with("@mod/"):
			return specifier
		return base_name.get_base_dir().path_join(specifier)

	func _load_module(module_name: String) -> Variant:
		if sources.has(module_name):
			return sources[module_name]
		return JSError.create(JSError.MODULE_ERROR, "Module not found: " + module_name)

func _run_tests() -> void:
	# 1. Synthetic Dictionary module + Custom JSModuleLoader + Source module
	var rt := JSRuntime.new()
	var loader := CustomVirtualLoader.new()
	loader.sources["@mod/math"] = "export const DOUBLE = (x) => x * 2;"
	rt.module_loader = loader

	var ctx := rt.create_context()
	assert_eq(ctx.register_module("game:cfg", {"BASE": 21}), OK, "register_module succeeds")
	assert_eq(ctx.register_module_source("game:extra", "export const OFFSET = 8;"), OK, "register_module_source succeeds")

	var mod = ctx.eval_module("""
		import { BASE } from "game:cfg";
		import { OFFSET } from "game:extra";
		import { DOUBLE } from "@mod/math";
		export const total = DOUBLE(BASE) + OFFSET;
	""", "entry:main")
	assert_true(mod is JSObject and mod.get_property("total") == 50, "synthetic + source + custom loader modules import together")
	rt.dispose()

	# 2. JSResourceModuleLoader path traversal defense
	var res_loader := JSResourceModuleLoader.new()
	res_loader.root_prefix = "res://scripts/"
	assert_eq(res_loader.resolve_specifier("res://scripts/a.js", "../../project.godot"), "", "JSResourceModuleLoader blocks ../ traversal")
	assert_eq(res_loader.resolve_specifier("res://scripts/a.js", "./ok.exe"), "", "JSResourceModuleLoader blocks disallowed extension")

	# 3. Signed bytecode package verification via JSMemoryModuleLoader
	var bc_rt := JSRuntime.new()
	var mem_loader := JSMemoryModuleLoader.new()
	bc_rt.module_loader = mem_loader
	var bc_ctx := bc_rt.create_context()

	var raw_bc = bc_ctx.compile_module("export const magic = 777;", "signed:mod")
	assert_true(raw_bc is PackedByteArray and raw_bc.size() > 15, "compile_module produces bytecode package")

	var key := "unit-test-hmac-key".to_utf8_buffer()
	var signed_bc := bc_ctx.sign_bytecode(raw_bc, key)
	var opts := JSBytecodeOptions.new()
	opts.verify_key = key
	mem_loader.bytecode_options = opts
	mem_loader.put_bytecode("signed:mod", signed_bc)

	var bc_mod = bc_ctx.eval_module("import { magic } from 'signed:mod'; export const out = magic;", "signed:entry")
	assert_true(bc_mod is JSObject and bc_mod.get_property("out") == 777, "signed bytecode loads via bytecode_options")

	# Tampered key must be rejected
	var bad_rt := JSRuntime.new()
	var bad_loader := JSMemoryModuleLoader.new()
	var bad_opts := JSBytecodeOptions.new()
	bad_opts.verify_key = "wrong-key".to_utf8_buffer()
	bad_loader.bytecode_options = bad_opts
	bad_loader.put_bytecode("signed:mod", signed_bc)
	bad_rt.module_loader = bad_loader
	var bad_ctx := bad_rt.create_context()
	var bad_res = bad_ctx.eval_module("import { magic } from 'signed:mod'; export const out = magic;", "bad:entry")
	assert_true(bad_res is JSError, "wrong HMAC key rejects signed bytecode")

	bad_rt.dispose()
	bc_rt.dispose()

	var shared := JSRuntime.new()
	var left := shared.create_context()
	var right := shared.create_context()
	assert_eq(left.register_module_source("局部", "export const n = 1"), OK, "Unicode module name")
	assert_false(right.has_registered_module("局部"), "Sibling context does not see module")
	assert_eq(right.register_module("局部", {"n": 2}), OK, "Sibling owns separate entry")
	assert_eq(left.register_module_source("局部", "export const n = 3"), OK, "Replace existing registration")
	assert_eq(shared.get_execution_stats()["registered_modules"], 2, "Count distinct module names per context")
	assert_eq(left.eval_module("import {n} from '局部'; export {n}", "entry:left").get_property("n"), 3, "Resolve local replacement")
	assert_true(left.unregister_module("局部"), "Remove local entry")
	assert_true(right.has_registered_module("局部"), "Sibling entry remains")
	assert_eq(right.register_module("os", {}), ERR_INVALID_PARAMETER, "Reserved name rejected")
	right.dispose()
	assert_eq(shared.get_execution_stats()["registered_modules"], 0, "Dispose releases entries")
	shared.dispose()
