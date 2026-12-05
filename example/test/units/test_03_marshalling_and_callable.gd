extends JSTestUnit

func _run_tests() -> void:
	var rt := JSRuntime.new()
	var ctx1 := rt.create_context()
	var ctx2 := rt.create_context()

	# TypedArray <-> Packed*Array (and native type check ignoring spoofed constructor getter)
	var bytes := PackedByteArray([1, 2, 3, 255])
	ctx1.set_global("buf", bytes)
	var out_bytes = ctx1.eval("buf[1] = 42; buf")
	assert_true(out_bytes is PackedByteArray and out_bytes.size() == 4 and out_bytes[1] == 42, "PackedByteArray <-> Uint8Array roundtrip")

	var ta_out = ctx1.eval("""
		globalThis.spoof_ran = false;
		const a = new Int32Array([10, -20, 30]);
		Object.defineProperty(a, 'constructor', {
			get() { globalThis.spoof_ran = true; return { name: 'Float64Array' }; }
		});
		a;
	""")
	assert_true(ta_out is PackedInt32Array and ta_out.size() == 3 and ta_out[1] == -20, "Int32Array uses native type ignoring spoofed constructor")
	assert_eq(ctx1.get_global("spoof_ran"), false, "TypedArray conversion never invokes JS constructor getter")

	# BigInt strict 64-bit range check
	assert_eq(ctx1.eval("9223372036854775807n"), 9223372036854775807, "INT64_MAX BigInt converts exactly")
	var bi_over = ctx1.eval("9223372036854775808n")
	assert_true(bi_over is JSError and bi_over.name == "RangeError", "BigInt > INT64_MAX returns RangeError")
	var bi_under = ctx1.eval("-9223372036854775809n")
	assert_true(bi_under is JSError and bi_under.name == "RangeError", "BigInt < INT64_MIN returns RangeError")

	# Dictionary <-> Plain Object & Map
	ctx1.set_global("cfg", {"hp": 100, "tags": ["boss", "fire"]})
	assert_eq(ctx1.eval("cfg.hp + ':' + cfg.tags[1]"), "100:fire", "Dictionary & Array pass to JS")

	# Bidirectional Callable <-> JSFunction & Signal connection
	ctx1.set_global("gd_add", func(a, b): return a + b)
	assert_eq(ctx1.eval("gd_add(15, 27)"), 42, "JS calls GDScript Callable")

	var js_mul: JSFunction = ctx1.eval("(x, y) => x * y")
	assert_eq(js_mul.invoke(6, 7), 42, "GDScript invokes JSFunction")
	var cb: Callable = js_mul.to_callable()
	assert_eq(cb.call(8, 9), 72, "JSFunction.to_callable() works directly")

	# Cross-context handle rejection (SECURITY_ERROR)
	var foreign_obj = ctx1.eval("new Date()")
	assert_false(ctx2.set_global("leaked", foreign_obj), "cross-context JSObject handle rejected")

	rt.dispose()
