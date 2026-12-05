#pragma once

#include <cstddef>
#include <unordered_set>

#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <quickjs.h>

namespace gdjs {

class JSContextImpl;

class Marshaller {
public:
    static constexpr int kDefaultMaxDepth = 32;
    static constexpr size_t kMaxContainerEntries = 1024 * 1024;

    // Converts a Godot Variant to a JSValue in ctx_impl.
    // Returns JS_EXCEPTION on error (e.g., cross-context handle SECURITY_ERROR or cycle limit).
    static JSValue variant_to_js(JSContextImpl *ctx_impl, const godot::Variant &val, int max_depth = kDefaultMaxDepth);

    // Leaves the JS exception pending on failure, for callers that must return it to QuickJS.
    static bool try_js_to_variant(JSContextImpl *ctx_impl, JSValueConst val, godot::Variant &out,
                                  int max_depth = kDefaultMaxDepth);

    // Used by JSObject::to_dictionary. Leaves a JS exception pending on failure.
    static godot::Dictionary js_object_to_dictionary(JSContextImpl *ctx_impl, JSValueConst obj, int max_depth);

private:
    struct ConversionState {
        size_t remaining_entries = kMaxContainerEntries;
        std::unordered_set<void *> visited;
    };

    static godot::Dictionary convert_object(
        JSContextImpl *ctx_impl, JSValueConst obj, int depth, int max_depth, ConversionState &state);
    static JSValue variant_to_js_impl(
        JSContextImpl *ctx_impl,
        const godot::Variant &val,
        int depth,
        int max_depth,
        std::unordered_set<const void *> *visited);

    static godot::Variant js_to_variant_impl(
        JSContextImpl *ctx_impl,
        JSValueConst val,
        int depth,
        int max_depth,
        ConversionState &state);
};

} // namespace gdjs
