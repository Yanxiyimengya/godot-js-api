#include "host/console.h"

#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/string_name.hpp>

#include <quickjs.h>

#include "core/js_context.h"
#include "core/js_runtime.h"

namespace gdjs {

namespace {

enum ConsoleLevelMagic : int {
    CONSOLE_LOG = 0,
    CONSOLE_INFO = 1,
    CONSOLE_WARN = 2,
    CONSOLE_ERROR = 3,
};

godot::StringName level_from_magic(int magic) {
    switch (magic) {
        case CONSOLE_INFO:
            return godot::StringName("info");
        case CONSOLE_WARN:
            return godot::StringName("warn");
        case CONSOLE_ERROR:
            return godot::StringName("error");
        case CONSOLE_LOG:
        default:
            return godot::StringName("log");
    }
}

godot::String format_js_arg(::JSContext *ctx, JSValueConst val) {
    if (JS_IsUndefined(val)) {
        return godot::String("undefined");
    }
    if (JS_IsNull(val)) {
        return godot::String("null");
    }
    if (JS_IsSymbol(val)) {
        // JS_ToCStringLen throws TypeError on Symbol per ES spec; avoid throwing from console.
        return godot::String("[Symbol]");
    }

    size_t len = 0;
    const char *cstr = JS_ToCStringLen(ctx, &len, val);
    if (cstr) {
        godot::String out = godot::String::utf8(cstr, static_cast<int64_t>(len));
        JS_FreeCString(ctx, cstr);
        return out;
    }

    // Clear any exception thrown by ToString (e.g. Object.create(null) or custom throwing toString).
    JSValue exc = JS_GetException(ctx);
    JS_FreeValue(ctx, exc);
    return godot::String("[unprintable]");
}

JSValue js_console_method(
    ::JSContext *ctx,
    JSValueConst /*this_val*/,
    int argc,
    JSValueConst *argv,
    int magic) {
    auto *ctx_impl = static_cast<JSContextImpl *>(JS_GetContextOpaque(ctx));
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return JS_UNDEFINED;
    }

    const auto &rt_impl = ctx_impl->runtime_impl();
    if (!rt_impl || rt_impl->is_disposed()) {
        return JS_UNDEFINED;
    }

    godot::String msg;
    for (int i = 0; i < argc; ++i) {
        if (i > 0) {
            msg += " ";
        }
        msg += format_js_arg(ctx, argv[i]);
    }

    rt_impl->emit_console_log(level_from_magic(magic), msg, ctx_impl->owner_godot_obj());
    return JS_UNDEFINED;
}

} // namespace

void install_console(JSContextImpl *ctx_impl) {
    if (!ctx_impl || ctx_impl->is_disposed()) {
        return;
    }

    ::JSContext *raw_ctx = ctx_impl->raw_context();
    if (!raw_ctx) {
        return;
    }

    JSValue console_obj = JS_NewObject(raw_ctx);
    if (JS_IsException(console_obj)) {
        JSValue exc = JS_GetException(raw_ctx);
        JS_FreeValue(raw_ctx, exc);
        return;
    }

    JS_SetPropertyStr(
        raw_ctx,
        console_obj,
        "log",
        JS_NewCFunctionMagic(raw_ctx, &js_console_method, "log", 0, JS_CFUNC_generic_magic, CONSOLE_LOG));
    JS_SetPropertyStr(
        raw_ctx,
        console_obj,
        "info",
        JS_NewCFunctionMagic(raw_ctx, &js_console_method, "info", 0, JS_CFUNC_generic_magic, CONSOLE_INFO));
    JS_SetPropertyStr(
        raw_ctx,
        console_obj,
        "warn",
        JS_NewCFunctionMagic(raw_ctx, &js_console_method, "warn", 0, JS_CFUNC_generic_magic, CONSOLE_WARN));
    JS_SetPropertyStr(
        raw_ctx,
        console_obj,
        "error",
        JS_NewCFunctionMagic(raw_ctx, &js_console_method, "error", 0, JS_CFUNC_generic_magic, CONSOLE_ERROR));

    JSValue global_obj = JS_GetGlobalObject(raw_ctx);
    JS_SetPropertyStr(raw_ctx, global_obj, "console", console_obj);
    JS_FreeValue(raw_ctx, global_obj);
}

} // namespace gdjs
