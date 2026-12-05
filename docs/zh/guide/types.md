# 类型转换

| Godot / GDScript | JavaScript | 转换规则 |
| --- | --- | --- |
| `null` | `null`、`undefined` | Godot 的空值转为 `null`。JS 的两种空值均返回 Godot 的 `null`。 |
| `bool` | `boolean` | 双向转换。 |
| `int` | `number`、`bigint` | 默认使用 `number`。启用 `int64_as_bigint` 可保留 64 位整数精度。JS `bigint` 必须在有符号 64 位范围内。 |
| `float` | `number` | JS 安全整数范围内的整数值返回 `int`，其他数值返回 `float`。 |
| `String`、`StringName`、`NodePath` | `string` | 转回 Godot 时得到 `String`。 |
| `Array` | `Array` | 递归转换数组元素。 |
| `Dictionary` | 普通对象或 `Map` | 字符串或 `StringName` 键转为对象属性。存在其他键时转为 `Map`。JS 普通对象与 `Map` 转回 `Dictionary`。 |
| `PackedByteArray` | `Uint8Array` | JS 的 `ArrayBuffer` 和表中未单列的 TypedArray 也按字节转回 `PackedByteArray`。 |
| `PackedInt32Array` | `Int32Array` | 双向转换。 |
| `PackedInt64Array` | `BigInt64Array` | 双向转换，保留 64 位整数。 |
| `PackedFloat32Array` | `Float32Array` | 双向转换。 |
| `PackedFloat64Array` | `Float64Array` | 双向转换。 |
| `PackedStringArray`、`PackedVector2Array`、`PackedVector3Array`、`PackedColorArray`、`PackedVector4Array` | [GodotValue](../reference/GodotValue.md) | 保留原类型。通过代理调用方法或按下标读写副本。 |
| `RID`、`Signal`、`Projection` | [GodotValue](../reference/GodotValue.md) | 保留原类型和该类型支持的操作。 |
| 向量、矩形、颜色、四元数、变换、平面、包围盒 | 对应的数学值包装 | 保留原类型。构造器和方法见[类参考](../reference/index.md)。 |
| `Object`、`Node`、`RefCounted` | Godot 对象代理 | 代理操作原对象。有效代理转回同一 Godot 对象。 |
| `Callable` | 可调用包装 | 可在 JS 调用，转回时恢复原 `Callable`。 |
| [JSFunction](../reference/JSFunction.md) | JS 函数 | JS 函数转为所属上下文的代理。在 GDScript 使用 `to_callable()` 可取得 `Callable`。 |
| [JSPromise](../reference/JSPromise.md) | JS `Promise` | 保留所属上下文及结算状态。 |
| [JSObject](../reference/JSObject.md) | JS 类实例、模块命名空间等对象 | 保留对象身份。通过 `to_dictionary()` 或 `to_array()` 可主动取得容器快照。 |

关闭 `CAP_TYPED_ARRAYS` 时，Godot 数值 Packed 数组也使用 [GodotValue](../reference/GodotValue.md)。数组和字典转换会复制容器。跨上下文传递数据时，先用 Godot 可转换的值表示内容，再传入目标上下文。
