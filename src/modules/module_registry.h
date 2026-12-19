#pragma once

#include <unordered_map>
#include <utility>
#include "modules/js_module_loader.h"

namespace gdjs {

struct RegisteredModuleEntry {
    enum class Kind {
        SYNTHETIC_DICT,
        SOURCE,
        BYTECODE,
    };

    Kind kind = Kind::SOURCE;
    godot::Dictionary exports;
    godot::String source_code;
    godot::PackedByteArray bytecode;
    godot::Ref<godot::JSBytecodeOptions> bytecode_options;
};

// Entries and loader reentry state are local to one JS context.
class ModuleRegistry {
    struct StringHash {
        size_t operator()(const godot::String &name) const noexcept { return name.hash(); }
    };
    std::unordered_map<godot::String, RegisteredModuleEntry, StringHash> entries_;
    bool loading_ = false;

    static bool valid_name(const godot::String &name) { return !name.is_empty() && name != "os"; }

public:
    godot::Error register_module(const godot::String &p_module_name, const godot::Dictionary &p_exports) {
        if (!valid_name(p_module_name)) return godot::ERR_INVALID_PARAMETER;
        RegisteredModuleEntry entry;
        entry.kind = RegisteredModuleEntry::Kind::SYNTHETIC_DICT;
        entry.exports = p_exports;
        entries_.insert_or_assign(p_module_name, std::move(entry));
        return godot::OK;
    }

    godot::Error register_module_source(const godot::String &p_module_name, const godot::String &p_source_code) {
        if (!valid_name(p_module_name)) return godot::ERR_INVALID_PARAMETER;
        RegisteredModuleEntry entry;
        entry.kind = RegisteredModuleEntry::Kind::SOURCE;
        entry.source_code = p_source_code;
        entries_.insert_or_assign(p_module_name, std::move(entry));
        return godot::OK;
    }

    godot::Error register_module_bytecode(
        const godot::String &p_module_name,
        const godot::PackedByteArray &p_bytecode,
        const godot::Ref<godot::JSBytecodeOptions> &p_options) {
        if (!valid_name(p_module_name)) return godot::ERR_INVALID_PARAMETER;
        RegisteredModuleEntry entry;
        entry.kind = RegisteredModuleEntry::Kind::BYTECODE;
        entry.bytecode = p_bytecode;
        entry.bytecode_options = p_options;
        entries_.insert_or_assign(p_module_name, std::move(entry));
        return godot::OK;
    }

    bool erase(const godot::String &name) { return entries_.erase(name) != 0; }
    bool contains(const godot::String &name) const { return entries_.contains(name); }
    const RegisteredModuleEntry *find(const godot::String &name) const {
        auto it = entries_.find(name);
        return it == entries_.end() ? nullptr : &it->second;
    }
    size_t size() const noexcept { return entries_.size(); }
    void clear() { entries_.clear(); }
    bool loading() const noexcept { return loading_; }

    class LoaderScope {
        ModuleRegistry &registry_;
        bool previous_;
    public:
        explicit LoaderScope(ModuleRegistry &registry)
            : registry_(registry), previous_(std::exchange(registry.loading_, true)) {}
        ~LoaderScope() { registry_.loading_ = previous_; }
        LoaderScope(const LoaderScope &) = delete;
        LoaderScope &operator=(const LoaderScope &) = delete;
    };
};

} // namespace gdjs
