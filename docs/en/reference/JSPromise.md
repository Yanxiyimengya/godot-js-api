# JSPromise

Inherits: `RefCounted`

Godot-side proxy for a JavaScript Promise.

## Description

A returned Promise may already be settled. Check `get_state()` before awaiting signals. Signals for already-settled Promises are emitted deferred.

## Methods

| Return Type | Method |
| --- | --- |
| `bool` | [`is_valid()`](#method-0) |
| `State` | [`get_state()`](#method-1) |
| `Variant` | [`get_result()`](#method-2) |

## Signals

| Signature |
| --- |
| [`resolved(value: Variant)`](#signal-0) |
| [`rejected(error: JSError)`](#signal-1) |
| [`settled(result: Variant, is_rejected: bool)`](#signal-2) |

## Enumerations

`State` defines the following members: `PENDING = 0`, `FULFILLED = 1`, and `REJECTED = 2`.

## Signal Descriptions

### resolved {#signal-0}

`resolved(value: Variant)`

Emitted when the Promise fulfills, passing the converted fulfillment value.

### rejected {#signal-1}

`rejected(error: JSError)`

Emitted when the Promise is rejected.

### settled {#signal-2}

`settled(result: Variant, is_rejected: bool)`

Emitted when the Promise settles. The second parameter indicates whether the settlement was a rejection.

## Method Descriptions

### is_valid {#method-0}

`is_valid() → bool`

Checks whether the Promise proxy is valid.

### get_state {#method-1}

`get_state() → State`

Returns whether the Promise is pending, fulfilled, or rejected.

### get_result {#method-2}

`get_result() → Variant`

Returns the settled result. When rejected, retrieve the error via the `rejected` signal.

## Example

```gdscript
if result is JSPromise:
    if result.get_state() == JSPromise.PENDING:
        await result.settled
    print(result.get_result())
```
