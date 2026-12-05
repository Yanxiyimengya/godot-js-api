#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/binder_common.hpp>
#include <godot_cpp/variant/string.hpp>

#include <quickjs.h>

namespace godot {

class JSError : public RefCounted {
    GDCLASS(JSError, RefCounted)

public:
    enum Code {
        OK = 0,
        SYNTAX_ERROR = 1,
        RUNTIME_ERROR = 2,
        MODULE_ERROR = 3,
        TIMEOUT_ERROR = 4,
        MEMORY_ERROR = 5,
        SECURITY_ERROR = 6,
        INVALID_STATE = 7,
    };

    JSError() = default;
    ~JSError() override = default;

    static Ref<JSError> create(Code p_code, const String &p_message, const String &p_name = "Error");

    Code get_code() const { return code_; }
    void set_code(Code p_code) { code_ = p_code; }

    String get_name() const { return name_; }
    void set_name(const String &p_name) { name_ = p_name; }

    String get_message() const { return message_; }
    void set_message(const String &p_message) { message_ = p_message; }

    String get_stack_trace() const { return stack_trace_; }
    void set_stack_trace(const String &p_stack_trace) { stack_trace_ = p_stack_trace; }

    String get_file_name() const { return file_name_; }
    void set_file_name(const String &p_file_name) { file_name_ = p_file_name; }

    int64_t get_line_number() const { return line_number_; }
    void set_line_number(int64_t p_line) { line_number_ = p_line; }

    int64_t get_column_number() const { return column_number_; }
    void set_column_number(int64_t p_col) { column_number_ = p_col; }

    String format() const;

protected:
    static void _bind_methods();

private:
    Code code_ = OK;
    String name_ = "Error";
    String message_;
    String stack_trace_;
    String file_name_;
    int64_t line_number_ = -1;
    int64_t column_number_ = -1;
};

} // namespace godot

VARIANT_ENUM_CAST(godot::JSError::Code);

namespace gdjs {

// Extracts the pending JS exception from raw_ctx into a structured JSError.
godot::Ref<godot::JSError> extract_js_error(
    ::JSContext *raw_ctx,
    godot::JSError::Code default_code = godot::JSError::RUNTIME_ERROR,
    bool timed_out = false);

// Converts an arbitrary JSValue (e.g. Promise rejection reason) into JSError.
godot::Ref<godot::JSError> js_value_to_error(
    ::JSContext *raw_ctx,
    JSValueConst val,
    godot::JSError::Code default_code = godot::JSError::RUNTIME_ERROR);

} // namespace gdjs
