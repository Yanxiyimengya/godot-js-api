# JSPromise

继承自 `RefCounted`

Godot 侧的 JavaScript Promise 代理。

## 描述

返回的 Promise 可能已结算。在等待信号前可先读取 `get_state()`。已有结算结果的信号会延后发出。

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `bool` | [`is_valid()`](#method-0) |
| `State` | [`get_state()`](#method-1) |
| `Variant` | [`get_result()`](#method-2) |

## 信号

| 签名 |
| --- |
| [`resolved(value: Variant)`](#signal-0) |
| [`rejected(error: JSError)`](#signal-1) |
| [`settled(result: Variant, is_rejected: bool)`](#signal-2) |

## 枚举

`State` 的成员为 `PENDING = 0`、`FULFILLED = 1` 和 `REJECTED = 2`。

## 信号说明

### resolved {#signal-0}

`resolved(value: Variant)`

Promise 兑现时发出，参数为转换后的兑现值。

### rejected {#signal-1}

`rejected(error: JSError)`

Promise 被拒绝时发出。

### settled {#signal-2}

`settled(result: Variant, is_rejected: bool)`

Promise 完成时发出。第二个参数标识结算结果是否是拒绝。

## 方法说明

### is_valid {#method-0}

`is_valid() → bool`

检查 Promise 代理是否有效。

### get_state {#method-1}

`get_state() → State`

返回待处理、已兑现或已拒绝状态。

### get_result {#method-2}

`get_result() → Variant`

返回已结算的结果。拒绝时可通过 `rejected` 信号获取错误。

## 示例

```gdscript
if result is JSPromise:
    if result.get_state() == JSPromise.PENDING:
        await result.settled
    print(result.get_result())
```
