# Using Godot Objects in JavaScript

Once a node is passed in via `set_global()`, JavaScript can access its Godot members directly. When `CAP_GODOT` is enabled, JavaScript can also instantiate nodes.

```gdscript
var runtime := JSRuntime.new()
var ctx := runtime.create_context(JSRuntime.CAP_DEFAULT | JSRuntime.CAP_GODOT)
ctx.set_global("parent", self)
ctx.set_excluded_members(PackedStringArray(["set_script"]))
ctx.eval("""
    const child = new Godot.Node2D();
    parent.add_child(child);
    child.position = parent.position;
""")
```

The exclusion list matches the member key accessed from JavaScript — both `node.set_script` and `node["set_script"]` match the same entry. Arguments passed to Godot methods follow each method's own rules. Node lifetimes are managed by the developer and the `SceneTree`, while JS proxies hold a strong reference to `RefCounted` objects until the proxy is garbage-collected.

The host can register `RefCounted`-derived GDScript constructors with `expose_script_class("Counter", Counter)` or build custom JS classes declaratively with `define_class()`.

## Native Values

`RID`, `Signal`, `Projection`, and non-numeric `Packed*Array` types use the `GodotValue` proxy. When TypedArrays are enabled, numeric `Packed*Array` types convert to their corresponding JavaScript TypedArrays. JavaScript can mutate an array copy and assign it back to a Godot property.

```gdscript
ctx.set_global("labels", PackedStringArray(["start"]))
print(ctx.eval("labels.call('append', 'end'); labels"))
```

JavaScript callbacks connected via `signal.call("connect", callback)` are automatically disconnected when the context is disposed.
