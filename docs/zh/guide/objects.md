# 在 JavaScript 中使用 Godot 对象

通过 `set_global()` 传入节点后，JS 可以直接访问 Godot 成员。启用 `CAP_GODOT` 后也可以创建节点。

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

禁用列表匹配 JS 正在访问的键。`node.set_script` 和 `node["set_script"]` 匹配同一项。传给 Godot 方法的参数按该方法自身的规则处理。节点的生命周期由开发者和场景树管理。JS 代理持有 `RefCounted` 引用，直到代理回收。

宿主可以用 `expose_script_class("Counter", Counter)` 注册 `RefCounted` 派生的 GDScript 构造器，用 `define_class()` 创建自定义 JS 类。

## 原生值

`RID`、`Signal`、`Projection` 和非数值 Packed 数组使用 GodotValue 代理。启用 TypedArray 时，数值 Packed 数组转换为对应的 JS TypedArray。JS 可以修改数组副本，再将它赋回 Godot 属性。

```gdscript
ctx.set_global("labels", PackedStringArray(["start"]))
print(ctx.eval("labels.call('append', 'end'); labels"))
```

通过 `signal.call("connect", callback)` 建立的 JS 回调会在上下文销毁时解除。
