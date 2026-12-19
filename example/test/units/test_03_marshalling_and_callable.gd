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

	_test_invocation(ctx2, foreign_obj)
	_test_conversion(ctx1)
	rt.dispose()

func _test_invocation(ctx: JSContext, foreign_obj: Variant) -> void:
	var sum: JSFunction = ctx.eval("(function(...a){return a.reduce((x,y)=>x+y, this?.base ?? 0)})")
	assert_eq(sum.invokev([]), 0, "Empty arguments")
	assert_eq(sum.invokev([1,2,3,4,5,6,7,8]), 36, "Inline argument limit")
	assert_eq(sum.invokev([1,2,3,4,5,6,7,8,9]), 45, "Overflow argument storage")
	assert_eq(sum.to_callable().callv([1,2,3,4,5,6,7,8,9]), 45, "Callable shares overflow handling")
	assert_eq(sum.call_with_this({"base": 5}, [7]), 12, "Explicit receiver")
	var ctor: JSFunction = ctx.eval("(class { constructor(x){this.x=x} add(y){return this.x+y} })")
	var instance: JSObject = ctor.construct([4])
	assert_eq(instance.call_method("add", [3]), 7, "Construct and call with receiver")
	assert_true(instance.call_method("missing", []) is JSError, "Missing method returns an error")
	assert_true(sum.invokev([1,2,foreign_obj]) is JSError, "Partial argument conversion failure")
	assert_eq(sum.invoke(3,4), 7, "Successful call after conversion failure")
	var fail: JSFunction = ctx.eval("() => { throw new Error('test') }")
	assert_true(fail.invoke() is JSError, "Thrown exception converted to JSError")

func _test_conversion(ctx: JSContext) -> void:
	assert_eq(ctx.eval("new Float32Array([1,2,3,4]).subarray(1,3)"), PackedFloat32Array([2,3]), "Typed array offset and length")
	assert_eq(ctx.eval("new Float64Array(0)"), PackedFloat64Array(), "Empty typed array")
	var inc: JSFunction = ctx.eval("a => a.map(v=>v+1)")
	var data := PackedFloat32Array([1,2])
	assert_eq(inc.invoke(data), PackedFloat32Array([2,3]), "Packed array batch roundtrip")
	assert_eq(data[0], 1.0, "Input retains value semantics")
	assert_true(ctx.set_global("record", {"__proto__": 42}), "Special dictionary key converted")
	assert_eq(ctx.eval("record.__proto__"), 42, "Dictionary key is an own property")
	var cache_before := int(ctx.get_runtime().get_execution_stats()["cached_names"])
	for i in 32:
		ctx.set_global("record", {"unique_%d" % i: i})
	assert_eq(ctx.get_runtime().get_execution_stats()["cached_names"], cache_before, "Data keys do not grow the member cache")
	var deep = ctx.eval("(() => {let a=1; for(let i=0;i<33;i++)a=[a]; return a})()")
	assert_true(deep is JSError and deep.name == "RangeError", "Excessive depth reports failure")
	var nested: Variant = 1
	for i in 33:
		nested = [nested]
	assert_false(ctx.set_global("nested", nested), "Excessive Godot depth fails")
	assert_eq(ctx.eval("1+2"), 3, "Context usable after conversion errors")

	# Exercise empty, inline, bulk and streaming array construction.
	var size_of: JSFunction = ctx.eval("a => a.length")
	for count in [0, 8, 9, 1024, 9000]:
		var values := []
		values.resize(count)
		values.fill(7)
		assert_eq(size_of.invoke(values), count, "Array length %d" % count)
	var sibling := ctx.get_runtime().create_context()
	var foreign = sibling.eval("new Date()")
	assert_true(size_of.invoke(["a","b",foreign]) is JSError, "Release partially built JS array on failure")
	sibling.dispose()
	assert_eq(size_of.invoke([1]), 1, "Array conversion recovers after error")
	assert_eq(ctx.eval("-2147483648"), -2147483648, "Signed integer fast path")
	assert_eq(typeof(ctx.eval("1.5")), TYPE_FLOAT, "Fraction remains a float")
	assert_eq(typeof(ctx.eval("9007199254740992")), TYPE_FLOAT, "Unsafe integer remains a float")
	ctx.set_global("zero", func(): return 11)
	ctx.set_global("one", func(v): return v + 1)
	assert_eq(ctx.eval("zero() + one(4)"), 16, "Zero and one argument host calls")

	# A retained JS closure outlives its global slot, including after GC.
	var received := []
	ctx.set_global("sink", func(values): received.append(values))
	ctx.eval("globalThis.sendBatch = sink")
	ctx.delete_global("sink")
	ctx.get_runtime().run_gc()
	var send: JSFunction = ctx.eval("values => { sendBatch(values) }")
	assert_eq(send.invoke(PackedFloat32Array([1,2])), null, "Void batch returns nil")
	assert_eq(received[0], PackedFloat32Array([1,2]), "Callback preserved after GC")
	assert_true(ctx.eval("sendBatch([1,{get fail(){throw Error('stop')}}])") is JSError, "Failing batch conversion")
	assert_eq(received.size(), 1, "Failed conversion does not reach host")
	ctx.eval("sendBatch([3,4])")
	assert_eq(received[1], [3,4], "Array conversion recovers after failure")
	ctx.delete_global("sendBatch")
	ctx.get_runtime().run_gc()
