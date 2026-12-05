# JSError

继承自 `RefCounted`

表示 JavaScript 执行或桥接错误。

## 描述

脚本求值和代理调用可以返回 `JSError`。可读取结构化字段，或调用 `format()` 获取可显示的错误文本。

## 属性

| 类型 | 属性 | 默认值 |
| --- | --- | --- |
| `Code` | [`code`](#property-0) | `OK` |
| `String` | [`name`](#property-1) | `"Error"` |
| `String` | [`message`](#property-2) |  |
| `String` | [`stack_trace`](#property-3) |  |
| `String` | [`file_name`](#property-4) |  |
| `int` | [`line_number`](#property-5) | `-1` |
| `int` | [`column_number`](#property-6) | `-1` |

## 方法

| 返回类型 | 方法 |
| --- | --- |
| `JSError` | [`static create(code: Code, message: String, name: String = "Error")`](#method-0) |
| `String` | [`format()`](#method-1) |

## 枚举

`Code` 的成员为 `OK = 0`、`SYNTAX_ERROR = 1`、`RUNTIME_ERROR = 2`、`MODULE_ERROR = 3`、`TIMEOUT_ERROR = 4`、`MEMORY_ERROR = 5`、`SECURITY_ERROR = 6` 和 `INVALID_STATE = 7`。

## 属性说明

### code {#property-0}

`code: Code`

| | 方法 |
| --- | --- |
| 设置 | `set_code()` |
| 读取 | `get_code()` |

插件定义的错误分类。

### name {#property-1}

`name: String`

| | 方法 |
| --- | --- |
| 设置 | `set_name()` |
| 读取 | `get_name()` |

错误名称，例如 `SyntaxError`。

### message {#property-2}

`message: String`

| | 方法 |
| --- | --- |
| 设置 | `set_message()` |
| 读取 | `get_message()` |

错误消息。

### stack_trace {#property-3}

`stack_trace: String`

| | 方法 |
| --- | --- |
| 设置 | `set_stack_trace()` |
| 读取 | `get_stack_trace()` |

JavaScript 堆栈文本。

### file_name {#property-4}

`file_name: String`

| | 方法 |
| --- | --- |
| 设置 | `set_file_name()` |
| 读取 | `get_file_name()` |

可识别的源文件名。

### line_number {#property-5}

`line_number: int`

| | 方法 |
| --- | --- |
| 设置 | `set_line_number()` |
| 读取 | `get_line_number()` |

源代码行号，未知时为 `-1`。

### column_number {#property-6}

`column_number: int`

| | 方法 |
| --- | --- |
| 设置 | `set_column_number()` |
| 读取 | `get_column_number()` |

源代码列号，未知时为 `-1`。

## 方法说明

### static create {#method-0}

`static create(code: Code, message: String, name: String = "Error") → JSError`

创建带分类、消息和名称的错误值。

### format {#method-1}

`format() → String`

拼接错误定位、名称、消息及可用堆栈。
