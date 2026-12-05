#include "core/js_error.h"

#include <godot_cpp/core/class_db.hpp>

namespace godot {

Ref<JSError> JSError::create(Code p_code, const String &p_message, const String &p_name) {
    Ref<JSError> err;
    err.instantiate();
    err->code_ = p_code;
    err->message_ = p_message;
    err->name_ = p_name;
    return err;
}

String JSError::format() const {
    String out = "[" + name_ + "] " + message_;
    if (!file_name_.is_empty()) {
        out += " (at " + file_name_;
        if (line_number_ >= 0) {
            out += ":" + String::num_int64(line_number_);
            if (column_number_ >= 0) {
                out += ":" + String::num_int64(column_number_);
            }
        }
        out += ")";
    }
    if (!stack_trace_.is_empty()) {
        out += "\n" + stack_trace_;
    }
    return out;
}

void JSError::_bind_methods() {
    ClassDB::bind_static_method("JSError", D_METHOD("create", "code", "message", "name"), &JSError::create, DEFVAL("Error"));
    ClassDB::bind_method(D_METHOD("format"), &JSError::format);

    ClassDB::bind_method(D_METHOD("get_code"), &JSError::get_code);
    ClassDB::bind_method(D_METHOD("set_code", "code"), &JSError::set_code);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "code", PROPERTY_HINT_ENUM,
                              "OK,SYNTAX_ERROR,RUNTIME_ERROR,MODULE_ERROR,TIMEOUT_ERROR,MEMORY_ERROR,SECURITY_ERROR,INVALID_STATE"),
                 "set_code", "get_code");

    ClassDB::bind_method(D_METHOD("get_name"), &JSError::get_name);
    ClassDB::bind_method(D_METHOD("set_name", "name"), &JSError::set_name);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "name"), "set_name", "get_name");

    ClassDB::bind_method(D_METHOD("get_message"), &JSError::get_message);
    ClassDB::bind_method(D_METHOD("set_message", "message"), &JSError::set_message);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "message"), "set_message", "get_message");

    ClassDB::bind_method(D_METHOD("get_stack_trace"), &JSError::get_stack_trace);
    ClassDB::bind_method(D_METHOD("set_stack_trace", "stack_trace"), &JSError::set_stack_trace);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "stack_trace"), "set_stack_trace", "get_stack_trace");

    ClassDB::bind_method(D_METHOD("get_file_name"), &JSError::get_file_name);
    ClassDB::bind_method(D_METHOD("set_file_name", "file_name"), &JSError::set_file_name);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "file_name"), "set_file_name", "get_file_name");

    ClassDB::bind_method(D_METHOD("get_line_number"), &JSError::get_line_number);
    ClassDB::bind_method(D_METHOD("set_line_number", "line_number"), &JSError::set_line_number);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "line_number"), "set_line_number", "get_line_number");

    ClassDB::bind_method(D_METHOD("get_column_number"), &JSError::get_column_number);
    ClassDB::bind_method(D_METHOD("set_column_number", "column_number"), &JSError::set_column_number);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "column_number"), "set_column_number", "get_column_number");

    BIND_ENUM_CONSTANT(OK);
    BIND_ENUM_CONSTANT(SYNTAX_ERROR);
    BIND_ENUM_CONSTANT(RUNTIME_ERROR);
    BIND_ENUM_CONSTANT(MODULE_ERROR);
    BIND_ENUM_CONSTANT(TIMEOUT_ERROR);
    BIND_ENUM_CONSTANT(MEMORY_ERROR);
    BIND_ENUM_CONSTANT(SECURITY_ERROR);
    BIND_ENUM_CONSTANT(INVALID_STATE);
}

} // namespace godot

namespace gdjs {

namespace {

godot::String js_prop_to_string(::JSContext *ctx, JSValueConst obj, const char *prop) {
    JSValue val = JS_GetPropertyStr(ctx, obj, prop);
    if (JS_IsException(val) || JS_IsUndefined(val) || JS_IsNull(val)) {
        JS_FreeValue(ctx, val);
        return godot::String();
    }
    size_t len = 0;
    const char *cstr = JS_ToCStringLen(ctx, &len, val);
    godot::String out;
    if (cstr) {
        out = godot::String::utf8(cstr, static_cast<int64_t>(len));
        JS_FreeCString(ctx, cstr);
    }
    JS_FreeValue(ctx, val);
    return out;
}

int64_t js_prop_to_int64(::JSContext *ctx, JSValueConst obj, const char *prop, int64_t fallback) {
    JSValue val = JS_GetPropertyStr(ctx, obj, prop);
    if (JS_IsException(val) || JS_IsUndefined(val) || JS_IsNull(val)) {
        JS_FreeValue(ctx, val);
        return fallback;
    }
    int64_t out = fallback;
    if (JS_ToInt64(ctx, &out, val) != 0) {
        out = fallback;
    }
    JS_FreeValue(ctx, val);
    return out;
}

} // namespace

godot::Ref<godot::JSError> js_value_to_error(
    ::JSContext *raw_ctx,
    JSValueConst val,
    godot::JSError::Code default_code) {
    godot::Ref<godot::JSError> err;
    err.instantiate();
    err->set_code(default_code);

    if (!raw_ctx || JS_IsUndefined(val) || JS_IsNull(val)) {
        err->set_name("Error");
        err->set_message("Unknown JavaScript error");
        return err;
    }

    if (JS_IsObject(val)) {
        godot::String name = js_prop_to_string(raw_ctx, val, "name");
        godot::String msg = js_prop_to_string(raw_ctx, val, "message");
        godot::String stack = js_prop_to_string(raw_ctx, val, "stack");
        godot::String file = js_prop_to_string(raw_ctx, val, "fileName");
        int64_t line = js_prop_to_int64(raw_ctx, val, "lineNumber", -1);
        int64_t col = js_prop_to_int64(raw_ctx, val, "columnNumber", -1);

        if (name.is_empty()) {
            name = "Error";
        }
        if (msg.is_empty()) {
            size_t len = 0;
            const char *cstr = JS_ToCStringLen(raw_ctx, &len, val);
            if (cstr) {
                msg = godot::String::utf8(cstr, static_cast<int64_t>(len));
                JS_FreeCString(raw_ctx, cstr);
            }
        }

        // Refine error code based on JS Error subclass / message.
        if (default_code == godot::JSError::RUNTIME_ERROR) {
            if (name == "SyntaxError") {
                err->set_code(godot::JSError::SYNTAX_ERROR);
            } else if (name == "InternalError" && msg.containsn("out of memory")) {
                err->set_code(godot::JSError::MEMORY_ERROR);
            } else if (name == "InternalError" && msg.containsn("interrupted")) {
                err->set_code(godot::JSError::TIMEOUT_ERROR);
            } else if (name == "SecurityError") {
                err->set_code(godot::JSError::SECURITY_ERROR);
            }
        }

        err->set_name(name);
        err->set_message(msg);
        err->set_stack_trace(stack);
        err->set_file_name(file);
        err->set_line_number(line);
        err->set_column_number(col);
    } else {
        size_t len = 0;
        const char *cstr = JS_ToCStringLen(raw_ctx, &len, val);
        godot::String msg;
        if (cstr) {
            msg = godot::String::utf8(cstr, static_cast<int64_t>(len));
            JS_FreeCString(raw_ctx, cstr);
        }
        err->set_name("Error");
        err->set_message(msg);
    }

    return err;
}

godot::Ref<godot::JSError> extract_js_error(
    ::JSContext *raw_ctx,
    godot::JSError::Code default_code,
    bool timed_out) {
    JSValue exc = JS_GetException(raw_ctx);
    godot::Ref<godot::JSError> err = js_value_to_error(raw_ctx, exc, default_code);
    JS_FreeValue(raw_ctx, exc);

    if (timed_out) {
        err->set_code(godot::JSError::TIMEOUT_ERROR);
        err->set_name("TimeoutError");
        if (err->get_message().is_empty() || err->get_message().containsn("interrupted")) {
            err->set_message("JavaScript execution exceeded timeout limit");
        }
    }
    return err;
}

} // namespace gdjs
