extends JSTestUnit

func _run_tests() -> void:
	var ctx := JSContext.new()
	ctx.register_builtin_types(PackedStringArray(["Vector2"]))

	var node := Node2D.new()
	node.name = "Hero"
	node.position = Vector2(10, 20)
	ctx.set_global("hero", node)

	# Direct Godot Object property & method access
	assert_eq(ctx.eval("hero.name"), "Hero", "Node.name accessible from JS")
	assert_eq(ctx.eval("hero.position"), Vector2(10, 20), "Node2D.position accessible from JS")

	# Method identity (===) & method call
	assert_eq(ctx.eval("hero.translate === hero.translate"), true, "Method trampoline identity preserved (===)")
	ctx.eval("hero.translate(new Vector2(5, -5));")
	assert_eq(node.position, Vector2(15, 15), "Node2D.translate mutates node position")

	# Excluded members policy (set_excluded_members) blocks access & previously saved method references
	ctx.eval("globalThis._saved_translate = hero.translate;")
	ctx.set_excluded_members(PackedStringArray(["translate", "get_tree", "name"]))
	assert_eq(ctx.eval("hero.name"), null, "set_excluded_members blocks excluded property (name)")
	assert_eq(ctx.eval("hero.get_tree"), null, "set_excluded_members blocks excluded method (get_tree)")
	var revoked = ctx.eval("globalThis._saved_translate.call(hero, new Vector2(1, 1))")
	assert_true(revoked is JSError and revoked.name == "TypeError", "Excluding member blocks previously saved method trampoline")

	# Clearing excluded members restores access
	ctx.set_excluded_members(PackedStringArray([]))
	assert_eq(ctx.eval("hero.name"), "Hero", "Clearing excluded members restores access")

	# Object conversion may re-enter Godot and revoke a write in progress.
	ctx.set_global("revoke", func(): ctx.set_excluded_members(PackedStringArray(["name"])))
	var denied = ctx.eval("hero.name = {get x(){revoke(); return 1}}")
	assert_true(denied is JSError and denied.name == "TypeError", "Reentrant write checks policy again")
	assert_eq(node.name, &"Hero", "Denied write leaves object untouched")
	ctx.set_excluded_members(PackedStringArray([]))
	ctx.delete_global("revoke")

	# Freed Node raises ReferenceError instead of crashing
	node.free()
	var freed_err = ctx.eval("hero.name")
	assert_true(freed_err is JSError and freed_err.name == "ReferenceError", "Freed Object raises ReferenceError")

	ctx.dispose()
