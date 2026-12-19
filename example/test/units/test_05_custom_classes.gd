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

	# The same wrapper must follow script changes, even with a warm name cache.
	var target := RefCounted.new()
	ctx.set_global("target", target)
	assert_eq(ctx.eval("target.split"), null, "Cache a missing member")
	target.set_script(SampleItem)
	assert_eq(ctx.eval("typeof target.split"), "function", "Attached script supplies a method")
	assert_eq(ctx.eval("target.count"), 1, "Read script property")
	target.set("count", 9)
	assert_eq(ctx.eval("target.count"), 9, "Lookup caches names but not values")
	ctx.set_excluded_members(PackedStringArray(["count"]))
	assert_eq(ctx.eval("target.count"), null, "Revocation clears last hit")
	ctx.set_excluded_members(PackedStringArray())
	assert_eq(ctx.eval("target.count"), 9, "Clearing policy restores reads")
	target.set_script(null)
	assert_eq(ctx.eval("target.split"), null, "Detached script removes cached method")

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

	# Ordinary and prototype-backed wrappers share a Godot script type.
	ctx.set_global("ordinary", SampleItem.new())
	assert_eq(ctx.eval("typeof ordinary.split"), "function", "Warm the shared method cache")
	assert_eq(ctx.eval("SampleItem.prototype.split = () => 77; it.split()"), 77, "Prototype overrides a warm Godot method")
	assert_eq(ctx.eval("ordinary.split(1).count"), 1, "Prototype does not affect ordinary wrappers")
	assert_eq(ctx.eval("delete SampleItem.prototype.split; it.split(1).count"), 1, "Deleting override restores Godot method")
	assert_eq(ctx.eval("Object.defineProperty(SampleItem.prototype, 'label', {get(){return this.id}}); it.label"), "potion", "Getter uses the instance receiver")
	ctx.set_excluded_members(PackedStringArray(["label"]))
	assert_eq(ctx.eval("it.label"), null, "Access policy precedes prototype lookup")

	ctx.dispose()

	var shared := JSRuntime.new()
	var a := shared.create_context()
	var b := shared.create_context()
	assert_eq(a.expose_script_class("LocalItem", SampleItem), OK, "Expose script in first registry")
	assert_eq(b.eval("typeof LocalItem"), "undefined", "No constructor in sibling context")
	assert_eq(b.expose_script_class("LocalItem", SampleItem), OK, "Expose independently in sibling")
	a.dispose()
	assert_eq(b.eval("new LocalItem('shield',2).id"), "shield", "Script index survives sibling disposal")
	shared.dispose()
