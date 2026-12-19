#pragma once

#include <memory>
#include <vector>
#include <godot_cpp/classes/script.hpp>

namespace gdjs {
struct CustomClassDescriptor;

// Constructor closures keep stable indices until the context is disposed.
class ClassRegistry {
    std::vector<std::shared_ptr<CustomClassDescriptor>> descriptors_;
    std::vector<godot::Ref<godot::Script>> scripts_;

public:
    size_t add_descriptor(const std::shared_ptr<CustomClassDescriptor> &descriptor) {
        descriptors_.push_back(descriptor);
        return descriptors_.size() - 1;
    }
    std::shared_ptr<CustomClassDescriptor> descriptor(size_t index) const {
        return index < descriptors_.size() ? descriptors_[index] : nullptr;
    }
    size_t add_script(const godot::Ref<godot::Script> &script) {
        scripts_.push_back(script);
        return scripts_.size() - 1;
    }
    godot::Ref<godot::Script> script(size_t index) const {
        return index < scripts_.size() ? scripts_[index] : godot::Ref<godot::Script>();
    }
    void clear() {
        descriptors_.clear();
        scripts_.clear();
    }
};

} // namespace gdjs
