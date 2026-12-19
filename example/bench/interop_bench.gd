extends Node
## Run from a Godot project containing the godot_js_runtime extension.
## godot --headless --path example res://bench/interop_bench.tscn
var n := 1024
var repetitions := 8
const ROUNDS := 11
var failed := false
var nodes: Array[Node2D] = []

func _ready() -> void:
	var args := OS.get_cmdline_user_args()
	if args.size() > 0:
		n = args[0].to_int()
		if n not in [1, 8, 32, 128, 1024]:
			push_error("Choose 1, 8, 32, 128 or 1024")
			get_tree().quit(2)
			return
	repetitions = 8192 / n
	call_deferred("_run")

func _run() -> void:
	var ctx := JSContext.new()
	var data := PackedFloat32Array()
	for i in n:
		nodes.append(Node2D.new())
		data.append(float(i))
	ctx.set_global("nodes", nodes)
	ctx.set_global("x", data)
	ctx.set_global("applyRotations", _apply_rotations)
	ctx.eval("globalThis.alt = x.map(v => v + 1); globalThis.flip = false;")
	var direct: JSFunction = ctx.eval("() => { const a=(flip=!flip)?alt:x; for(let i=0;i<a.length;i++) nodes[i].rotation = a[i]; }")
	var batch: JSFunction = ctx.eval("() => { applyRotations((flip=!flip)?alt:x); }")
	var reads: JSFunction = ctx.eval("() => { let s=0; for(let i=0;i<nodes.length;i++) s+=nodes[i].rotation; return s; }")
	var method: JSFunction = ctx.eval("() => { let s=0; for(let i=0;i<nodes.length;i++) s+=nodes[i].get_rotation(); return s; }")
	var saved_method: JSFunction = ctx.eval("(() => { const get=nodes[0].get_rotation; return () => { let s=0; for(let i=0;i<nodes.length;i++) s+=get.call(nodes[i]); return s; }; })()")
	var inc: JSFunction = ctx.eval("x => x + 1")
	var inc_array: JSFunction = ctx.eval("a => { for(let i=0;i<a.length;i++) a[i]+=1; return a; }")
	var plain := Array(data)
	print("n=",n," repetitions=",repetitions," samples=",ROUNDS," build=",Engine.get_version_info().string)
	for item in [["write.direct", direct], ["write.batch", batch]]:
		for node in nodes:
			node.rotation = -1
		_measure(item[0], item[1].invoke)
		for i in n:
			if nodes[i].rotation != data[i]:
				_fail(item[0])
	for item in [["read.property",reads],["read.method",method],["read.saved_method",saved_method]]:
		if _measure(item[0],item[1].invoke) != n*(n-1)/2:
			_fail(item[0])
	for item in [["inc.scalar",_scalar.bind(inc,data)],["inc.array",inc_array.invoke.bind(plain)],["inc.packed",inc_array.invoke.bind(data)]]:
		var result = _measure(item[0],item[1])
		if not (result is Array or result is PackedFloat32Array) or result.size() != n:
			_fail(item[0])
			continue
		for i in n:
			if result[i] != float(i+1) or data[i] != float(i) or plain[i] != float(i):
				_fail(item[0])
				break
	ctx.set_global("applySetters", _apply_setters)
	var setters: JSFunction = ctx.eval("() => { applySetters((flip=!flip)?alt:x); }")
	for node in nodes:
		node.rotation = -1
	_measure("write.batch_setters", setters.invoke)
	for i in n:
		if nodes[i].rotation != data[i]:
			_fail("write.batch_setters")
	# Keep the same packed payload and host callback, without node writes.
	ctx.set_global("packedLength", func(values: PackedFloat32Array): return values.size())
	var transfer: JSFunction = ctx.eval("() => packedLength(x)")
	repetitions = 512
	if _measure("call.packed_length", transfer.invoke) != n:
		_fail("call.packed_length")
	ctx.dispose()
	for node in nodes:
		node.free()
	print("CHECK ", "FAIL" if failed else "PASS")
	get_tree().quit(1 if failed else 0)

func _scalar(inc: JSFunction, data: PackedFloat32Array) -> PackedFloat32Array:
	var output := PackedFloat32Array()
	output.resize(n)
	for i in n:
		output[i] = inc.invoke(data[i])
	return output

func _apply_rotations(values: PackedFloat32Array) -> void:
	for i in values.size():
		nodes[i].rotation = values[i]

func _apply_setters(values: PackedFloat32Array) -> void:
	for i in values.size():
		var node: Node2D = nodes[i]
		node.set_rotation(values[i])

func _measure(label: String, f: Callable) -> Variant:
	var samples: Array[float] = []
	var result
	for r in ROUNDS+2:
		var start := Time.get_ticks_usec()
		for i in repetitions:
			result = f.call()
			if result is JSError:
				_fail(result.format())
				return result
		if r >= 2:
			samples.append(float(Time.get_ticks_usec()-start)/repetitions)
	samples.sort()
	print("%s us per %d | median %.2f | min %.2f | max %.2f" % [label,n,samples[ROUNDS/2],samples.front(),samples.back()])
	return result

func _fail(label: String) -> void:
	failed = true
	push_error(label)
