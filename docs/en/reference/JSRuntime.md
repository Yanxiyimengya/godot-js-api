# JSRuntime

Inherits: `RefCounted`

Manages the QuickJS virtual machine and context scheduling.

## Description

Contexts within the same runtime share memory, execution timeouts, and a module loader. Capabilities are configured independently per context via `create_context()`.

## Properties

| Type | Property | Default |
| --- | --- | --- |
| `int` | [`memory_limit_bytes`](#property-0) | `33554432` |
| `int` | [`max_stack_size_bytes`](#property-1) | `524288` |
| `int` | [`execution_timeout_ms`](#property-2) | `1000` |
| `bool` | [`auto_drain_jobs`](#property-3) | `true` |
| `int` | [`max_pending_timers`](#property-4) | `4096` |
| `JSModuleLoader` | [`module_loader`](#property-5) | `null` |

## Methods

| Return Type | Method |
| --- | --- |
| `JSContext` | [`create_context(capabilities: int = CAP_DEFAULT)`](#method-0) |
| `int` | [`poll(delta_sec: float = 0.0, max_jobs: int = -1, max_timers: int = -1, budget_usec: int = 0)`](#method-1) |
| `int` | [`step(delta_sec: float = 0.0, max_jobs: int = 1, max_timers: int = 1, budget_usec: int = 2000)`](#method-2) |
| `void` | [`pause()`](#method-3) |
| `void` | [`resume()`](#method-4) |
| `bool` | [`is_paused()`](#method-5) |
| `Dictionary` | [`get_execution_stats()`](#method-6) |
| `Dictionary` | [`get_memory_usage()`](#method-7) |
| `void` | [`run_gc()`](#method-8) |
| `int` | [`get_owner_thread_id()`](#method-9) |
| `bool` | [`is_tainted()`](#method-10) |
| `bool` | [`is_disposed()`](#method-11) |
| `void` | [`dispose()`](#method-12) |

## Signals

| Signature |
| --- |
| [`console_logged(level: StringName, message: String, context: JSContext)`](#signal-0) |

## Enumerations

| Capability | Purpose |
| --- | --- |
| `CAP_DEFAULT` | Enables TypedArray, RegExp, Date, and BigInt. Core JS is initialized by the context. |
| `CAP_TYPED_ARRAYS`, `CAP_REGEXP`, `CAP_DATE`, `CAP_BIGINT` | Individually enables the corresponding built-in feature. |
| `CAP_CONSOLE` | Enables `console`. |
| `CAP_TIMERS` | Enables global timer functions. |
| `CAP_GODOT` | Injects the `Godot` namespace, exposing native class constructors and engine singletons. |
| `CAP_OS` | Allows importing QuickJS `os`. System calls use the Godot process's permissions. |

## Signal Descriptions

### console_logged {#signal-0}

`console_logged(level: StringName, message: String, context: JSContext)`

Emitted when a context with `CAP_CONSOLE` enabled calls `console.log()`, `info()`, `warn()`, or `error()`.

## Property Descriptions

### memory_limit_bytes {#property-0}

`memory_limit_bytes: int`

| | Method |
| --- | --- |
| Setter | `set_memory_limit_bytes()` |
| Getter | `get_memory_limit_bytes()` |

Sets the QuickJS heap memory limit. `0` means unlimited.

### max_stack_size_bytes {#property-1}

`max_stack_size_bytes: int`

| | Method |
| --- | --- |
| Setter | `set_max_stack_size_bytes()` |
| Getter | `get_max_stack_size_bytes()` |

Sets the maximum stack size of the QuickJS virtual machine.

### execution_timeout_ms {#property-2}

`execution_timeout_ms: int`

| | Method |
| --- | --- |
| Setter | `set_execution_timeout_ms()` |
| Getter | `get_execution_timeout_ms()` |

Sets the timeout for a single JS execution. `0` means unlimited. Active native calls must return on their own.

### auto_drain_jobs {#property-3}

`auto_drain_jobs: bool`

| | Method |
| --- | --- |
| Setter | `set_auto_drain_jobs()` |
| Getter | `get_auto_drain_jobs()` |

Controls whether microtasks are drained when the outermost synchronous call exits. When disabled, the host advances them using `poll()` or `step()`.

### max_pending_timers {#property-4}

`max_pending_timers: int`

| | Method |
| --- | --- |
| Setter | `set_max_pending_timers()` |
| Getter | `get_max_pending_timers()` |

Limits the number of pending global timers. `0` disallows creating timers; negative values mean unlimited.

### module_loader {#property-5}

`module_loader: JSModuleLoader`

| | Method |
| --- | --- |
| Setter | `set_module_loader()` |
| Getter | `get_module_loader()` |

Sets the shared module loader. Registered context modules and the built-in `os` module follow their respective resolution rules.

## Method Descriptions

### create_context {#method-0}

`create_context(capabilities: int = CAP_DEFAULT) → JSContext`

Creates an independent JS context sharing this runtime.

### poll {#method-1}

`poll(delta_sec: float = 0.0, max_jobs: int = -1, max_timers: int = -1, budget_usec: int = 0) → int`

Drains microtasks, timers, and ready `os` callbacks, returning the number of items executed. Negative counts and a zero time budget mean unlimited. Scheduled tasks do not advance while paused.

### step {#method-2}

`step(delta_sec: float = 0.0, max_jobs: int = 1, max_timers: int = 1, budget_usec: int = 2000) → int`

Advances tasks up to the given quota while preserving the previous paused state.

### pause {#method-3}

`pause() → void`

Pauses scheduling of regular timers, microtasks, `os` callbacks, and external signal callbacks. Explicit synchronous evaluation can still run.

### resume {#method-4}

`resume() → void`

Resumes regular scheduling.

### is_paused {#method-5}

`is_paused() → bool`

Returns whether the runtime is currently paused.

### get_execution_stats {#method-6}

`get_execution_stats() → Dictionary`

Reads timing, timeout, context, handle, queue, and event counters. `os_events_executed` is the count of successfully dispatched `os` events.

The cached_names and cached_members fields sum current name and resolved member counts across contexts. Dictionary data keys do not populate the name cache.

### get_memory_usage {#method-7}

`get_memory_usage() → Dictionary`

Reads QuickJS allocated bytes, used bytes, and object counts. Godot object memory is tracked separately.

### run_gc {#method-8}

`run_gc() → void`

Explicitly runs QuickJS garbage collection and processes deferred releases.

### get_owner_thread_id {#method-9}

`get_owner_thread_id() → int`

Returns the ID of the thread that owns this runtime.

### is_tainted {#method-10}

`is_tainted() → bool`

Checks whether the runtime has entered a tainted state due to a timeout or memory error.

### is_disposed {#method-11}

`is_disposed() → bool`

Checks whether disposal has been requested for the runtime.

### dispose {#method-12}

`dispose() → void`

Frees the runtime, all contexts, and all owned JS proxies.

## Example

```gdscript
runtime.auto_drain_jobs = false
runtime.pause()
runtime.step(0.0, 1, 0)
runtime.resume()
runtime.poll(delta, 64, 64, 2000)
```
