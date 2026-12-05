# JSError

Inherits: `RefCounted`

Represents a JavaScript execution or bridging error.

## Description

Script evaluation and proxy calls can return a `JSError`. Read the structured fields directly, or call `format()` to obtain displayable error text.

## Properties

| Type | Property | Default |
| --- | --- | --- |
| `Code` | [`code`](#property-0) | `OK` |
| `String` | [`name`](#property-1) | `"Error"` |
| `String` | [`message`](#property-2) |  |
| `String` | [`stack_trace`](#property-3) |  |
| `String` | [`file_name`](#property-4) |  |
| `int` | [`line_number`](#property-5) | `-1` |
| `int` | [`column_number`](#property-6) | `-1` |

## Methods

| Return Type | Method |
| --- | --- |
| `JSError` | [`static create(code: Code, message: String, name: String = "Error")`](#method-0) |
| `String` | [`format()`](#method-1) |

## Enumerations

`Code` defines the following members: `OK = 0`, `SYNTAX_ERROR = 1`, `RUNTIME_ERROR = 2`, `MODULE_ERROR = 3`, `TIMEOUT_ERROR = 4`, `MEMORY_ERROR = 5`, `SECURITY_ERROR = 6`, and `INVALID_STATE = 7`.

## Property Descriptions

### code {#property-0}

`code: Code`

| | Method |
| --- | --- |
| Setter | `set_code()` |
| Getter | `get_code()` |

Extension-defined error category.

### name {#property-1}

`name: String`

| | Method |
| --- | --- |
| Setter | `set_name()` |
| Getter | `get_name()` |

Error name, such as `SyntaxError`.

### message {#property-2}

`message: String`

| | Method |
| --- | --- |
| Setter | `set_message()` |
| Getter | `get_message()` |

Error message.

### stack_trace {#property-3}

`stack_trace: String`

| | Method |
| --- | --- |
| Setter | `set_stack_trace()` |
| Getter | `get_stack_trace()` |

JavaScript stack trace text.

### file_name {#property-4}

`file_name: String`

| | Method |
| --- | --- |
| Setter | `set_file_name()` |
| Getter | `get_file_name()` |

Identified source file name.

### line_number {#property-5}

`line_number: int`

| | Method |
| --- | --- |
| Setter | `set_line_number()` |
| Getter | `get_line_number()` |

Source line number, or `-1` if unknown.

### column_number {#property-6}

`column_number: int`

| | Method |
| --- | --- |
| Setter | `set_column_number()` |
| Getter | `get_column_number()` |

Source column number, or `-1` if unknown.

## Method Descriptions

### static create {#method-0}

`static create(code: Code, message: String, name: String = "Error") → JSError`

Creates an error value with the specified category, message, and name.

### format {#method-1}

`format() → String`

Formats the error location, name, message, and available stack trace into a single string.
