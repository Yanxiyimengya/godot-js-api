extends JSTestUnit

class SampleItem extends RefCounted:
	var id: String = ""
	var count: int = 1

	func _init(p_id: String = "default", p_count: int = 1) -> void:
		id = p_id
		count = p_count

	func split(amount: int) -> SampleItem:
		count -= amount
		return SampleItem.new(id, amount)

class NonRefNode extends Node:
	var tag: String = "node"

func _run_tests() -> void:
	var ctx := JSContext.new()

	# 1. expose_script_class (RefCounted)
	assert_eq(ctx.expose_script_class("SampleItem", SampleItem), OK, "expose_script_class succeeds for RefCounted")
	assert_eq(ctx.eval("const it = new SampleItem('potion', 5); const s = it.split(2); `${s.id}:${s.count}:${it.count}`"), "potion:2:3", "JS instantiates and calls GDScript class")
	assert_eq(ctx.eval("it instanceof SampleItem"), true, "instanceof works for exposed GDScript class")

	# Non-RefCounted script must be rejected
	assert_eq(ctx.expose_script_class("NonRefNode", NonRefNode), ERR_INVALID_PARAMETER, "expose_script_class rejects Node-derived script")

	# 2. JSClassBuilder (define_class)
	var buff_ctor = ctx.define_class("Buff", true) \
		.set_constructor(func(args): return {"power": float(args[0])}) \
		.add_property("power", func(st): return st["power"], func(st, v): st["power"] = float(v)) \
		.add_method("boost", func(st, args): st["power"] *= float(args[0]); return st["power"]) \
		.add_static_method("create_default", func(_args): return {"preset": true}) \
		.add_constant("MAX_STACK", 5) \
		.build()
	assert_true(buff_ctor is JSFunction, "JSClassBuilder.build() returns constructor JSFunction")
	assert_eq(ctx.eval("const b = new Buff(2.5); b.boost(4); b.power"), 10.0, "JSClassBuilder instance method & property")
	assert_eq(ctx.eval("b.power = 42; b.power"), 42.0, "JSClassBuilder property setter works")
	assert_eq(ctx.eval("Buff.MAX_STACK"), 5, "JSClassBuilder static constant exposed")
	assert_eq(ctx.eval("Buff.create_default().preset"), true, "JSClassBuilder static method works")

	ctx.dispose()
