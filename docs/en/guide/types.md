# Type Conversion

| Godot / GDScript | JavaScript | Conversion Rules |
| --- | --- | --- |
| `null` | `null`, `undefined` | Godot `null` converts to `null`. Both JS nullish values return Godot `null`. |
| `bool` | `boolean` | Bidirectional conversion. |
| `int` | `number`, `bigint` | Uses `number` by default. Enable `int64_as_bigint` to preserve full 64-bit integer precision. JS `bigint` must fit in a signed 64-bit integer. |
| `float` | `number` | Integer values within JS safe integer range return `int`; other numbers return `float`. |
| `String`, `StringName`, `NodePath` | `string` | Converts back to Godot as `String`. |
| `Array` | `Array` | Converts elements recursively. |
| `Dictionary` | Plain Object or `Map` | String / `StringName` keys convert to object properties; dictionaries with other key types convert to `Map`. Plain JS objects and `Map` convert back to `Dictionary`. |
| `PackedByteArray` | `Uint8Array` | JS `ArrayBuffer` and other unlisted TypedArrays also convert byte-for-byte back to `PackedByteArray`. |
| `PackedInt32Array` | `Int32Array` | Bidirectional conversion. |
| `PackedInt64Array` | `BigInt64Array` | Bidirectional conversion, preserving 64-bit integers. |
| `PackedFloat32Array` | `Float32Array` | Bidirectional conversion. |
| `PackedFloat64Array` | `Float64Array` | Bidirectional conversion. |
| `PackedStringArray`, `PackedVector2Array`, `PackedVector3Array`, `PackedColorArray`, `PackedVector4Array` | [GodotValue](../reference/GodotValue.md) | Preserves original type. Invoke methods or index into copies via the proxy. |
| `RID`, `Signal`, `Projection` | [GodotValue](../reference/GodotValue.md) | Preserves original type and supported operations. |
| Vectors, Rects, Color, Quaternion, Transforms, Plane, AABB | Matching Math Value Wrappers | Preserves original type. See [Class Reference](../reference/index.md) for constructors and methods. |
| `Object`, `Node`, `RefCounted` | Godot Object Proxy | Operates on the underlying object; valid proxies unwrap back to the same Godot object. |
| `Callable` | Callable Wrapper | Invocable from JS. A function returned to Godot becomes a JSFunction. Use to_callable() for a callback. |
| [JSFunction](../reference/JSFunction.md) | JS Function | Wrapped as a context-bound proxy. Call `to_callable()` in GDScript to obtain a native `Callable`. |
| [JSPromise](../reference/JSPromise.md) | JS `Promise` | Preserves owning context and settlement state. |
| [JSObject](../reference/JSObject.md) | JS Class Instances, Module Namespaces, etc. | Preserves object identity. Call `to_dictionary()` or `to_array()` to take a container snapshot. |

When `CAP_TYPED_ARRAYS` is disabled, numeric Godot `Packed*Array` types also use [GodotValue](../reference/GodotValue.md). Array and Dictionary conversions copy containers. To pass data across contexts, represent it as plain Godot-convertible values before passing it to the target context.

The default conversion depth limit is 32 in both directions. Arrays and dictionaries share a limit of 1,048,576 entries per top-level value. Exceeding either limit raises a RangeError. The set_global method returns false and reports the error by signal. Numeric packed arrays use a separate copying path for bulk data.
