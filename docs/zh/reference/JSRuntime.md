# JSRuntime

继承自 `RefCounted`

管理 QuickJS 虚拟机和上下文调度。

## 描述

同一个运行时中的上下文共享内存、执行超时和模块加载器。能力位通过 `create_context()` 为每个上下文独立配置。

## 属性

| 类型 | 属性 | 默认值 |
| --- | --- | --- |
| `int` | [`memory_limit_bytes`](#property-0) | `33554432` |
| `int` | [`max_stack_size_bytes`](#property-1) | `524288` |
| `int` | [`execution_timeout_ms`](#property-2) | `1000` |
| `bool` | [`auto_drain_jobs`](#property-3) | `true` |
| `int` | [`max_pending_timers`](#property-4) | `4096` |
| `JSModuleLoader` | [`module_loader`](#property-5) | `null` |

## 方法

| 返回类型 | 方法 |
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

## 信号

| 签名 |
| --- |
| [`console_logged(level: StringName, message: String, context: JSContext)`](#signal-0) |

## 枚举

| 能力 | 用途 |
| --- | --- |
| `CAP_DEFAULT` | 启用 TypedArray、RegExp、Date 和 BigInt。基础 JS 由上下文初始化。 |
| `CAP_TYPED_ARRAYS`、`CAP_REGEXP`、`CAP_DATE`、`CAP_BIGINT` | 单独启用相应的内置功能。 |
| `CAP_CONSOLE` | 开启 `console`。 |
| `CAP_TIMERS` | 开启全局定时器函数。 |
| `CAP_GODOT` | 注入 `Godot` 命名空间，开放原生类构造器和引擎单例。 |
| `CAP_OS` | 允许导入 QuickJS `os`。系统调用使用 Godot 进程权限。 |

## 信号说明

### console_logged {#signal-0}

`console_logged(level: StringName, message: String, context: JSContext)`

启用 `CAP_CONSOLE` 的上下文调用 `console.log()`、`info()`、`warn()` 或 `error()` 时发出。

## 属性说明

### memory_limit_bytes {#property-0}

`memory_limit_bytes: int`

| | 方法 |
| --- | --- |
| 设置 | `set_memory_limit_bytes()` |
| 读取 | `get_memory_limit_bytes()` |

设置 QuickJS 堆内存上限。0 表示不限。

### max_stack_size_bytes {#property-1}

`max_stack_size_bytes: int`

| | 方法 |
| --- | --- |
| 设置 | `set_max_stack_size_bytes()` |
| 读取 | `get_max_stack_size_bytes()` |

设置 QuickJS 虚拟机的栈大小上限。

### execution_timeout_ms {#property-2}

`execution_timeout_ms: int`

| | 方法 |
| --- | --- |
| 设置 | `set_execution_timeout_ms()` |
| 读取 | `get_execution_timeout_ms()` |

设置单次 JS 执行的超时。0 表示不限。正在运行的原生调用需自行返回。

### auto_drain_jobs {#property-3}

`auto_drain_jobs: bool`

| | 方法 |
| --- | --- |
| 设置 | `set_auto_drain_jobs()` |
| 读取 | `get_auto_drain_jobs()` |

设置最外层同步调用退出时是否推进微任务。关闭后由宿主用 `poll()` 或 `step()` 推进。

### max_pending_timers {#property-4}

`max_pending_timers: int`

| | 方法 |
| --- | --- |
| 设置 | `set_max_pending_timers()` |
| 读取 | `get_max_pending_timers()` |

限制待处理的全局定时器数。0 禁止创建，负数表示不限。

### module_loader {#property-5}

`module_loader: JSModuleLoader`

| | 方法 |
| --- | --- |
| 设置 | `set_module_loader()` |
| 读取 | `get_module_loader()` |

设置共享模块加载器。已注册上下文模块和内置 `os` 按各自的解析规则处理。

## 方法说明

### create_context {#method-0}

`create_context(capabilities: int = CAP_DEFAULT) → JSContext`

创建共享此运行时的独立 JS 上下文。

### poll {#method-1}

`poll(delta_sec: float = 0.0, max_jobs: int = -1, max_timers: int = -1, budget_usec: int = 0) → int`

推进微任务、定时器和就绪的 `os` 回调，返回执行项数。负任务数和零时间预算表示不限。暂停时常规任务不推进。

### step {#method-2}

`step(delta_sec: float = 0.0, max_jobs: int = 1, max_timers: int = 1, budget_usec: int = 2000) → int`

按给定额度推进任务，保留原暂停状态。

### pause {#method-3}

`pause() → void`

暂停常规定时器、微任务、`os` 回调及外部信号回调的调度。显式同步求值仍可执行。

### resume {#method-4}

`resume() → void`

恢复常规调度。

### is_paused {#method-5}

`is_paused() → bool`

返回运行时当前是否暂停。

### get_execution_stats {#method-6}

`get_execution_stats() → Dictionary`

读取耗时、超时、上下文、句柄、队列和事件计数。`os_events_executed` 为成功派发的 `os` 事件数。

cached_names 和 cached_members 分别汇总各上下文当前缓存的名称和已解析的成员条目数。字典数据键不会常驻名称缓存。

### get_memory_usage {#method-7}

`get_memory_usage() → Dictionary`

读取 QuickJS 的分配字节、使用字节和对象计数。Godot 对象内存独立统计。

### run_gc {#method-8}

`run_gc() → void`

主动执行 QuickJS 垃圾回收，并处理延迟释放。

### get_owner_thread_id {#method-9}

`get_owner_thread_id() → int`

返回运行时所属线程的 ID。

### is_tainted {#method-10}

`is_tainted() → bool`

检查运行时是否因超时或内存错误进入异常状态。

### is_disposed {#method-11}

`is_disposed() → bool`

检查运行时是否已请求销毁。

### dispose {#method-12}

`dispose() → void`

释放运行时、全部上下文及所属 JS 代理。

## 示例

```gdscript
runtime.auto_drain_jobs = false
runtime.pause()
runtime.step(0.0, 1, 0)
runtime.resume()
runtime.poll(delta, 64, 64, 2000)
```
