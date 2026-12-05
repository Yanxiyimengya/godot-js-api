extends JSTestUnit

func _run_tests() -> void:
	var ctx := JSContext.new()

	# Basic evaluation
	assert_eq(ctx.eval("1 + 2 * 3"), 7, "basic arithmetic eval")
	assert_eq(ctx.eval("'hello' + ' ' + 'godot'"), "hello godot", "string concatenation eval")

	# Globals read / write / has / delete
	assert_true(ctx.set_global("score", 100), "set_global returns true")
	assert_true(ctx.has_global("score"), "has_global finds score")
	assert_eq(ctx.get_global("score"), 100, "get_global returns score")
	assert_eq(ctx.eval("score += 25; score"), 125, "JS mutates global")
	assert_true(ctx.delete_global("score"), "delete_global removes score")
	assert_false(ctx.has_global("score"), "has_global false after delete")

	# Syntax & runtime JSError
	var syn = ctx.eval("function ( {", "broken_syntax.js")
	assert_is_error(syn, JSError.SYNTAX_ERROR, "syntax error returns SYNTAX_ERROR")
	assert_true(syn is JSError and syn.format().contains("SyntaxError"), "JSError.format() includes SyntaxError")

	var rt_err = ctx.eval("throw new RangeError('out of bounds');", "boom.js")
	assert_is_error(rt_err, JSError.RUNTIME_ERROR, "thrown error returns RUNTIME_ERROR")
	assert_true(rt_err is JSError and rt_err.name == "RangeError" and rt_err.message == "out of bounds", "JSError preserves name and message")

	# Multi-context isolation under shared runtime
	var rt := JSRuntime.new()
	var c1 := rt.create_context()
	var c2 := rt.create_context()
	c1.set_global("secret", "ctx1_only")
	assert_false(c2.has_global("secret"), "contexts in same runtime have isolated globalThis")

	rt.dispose()
	ctx.dispose()
