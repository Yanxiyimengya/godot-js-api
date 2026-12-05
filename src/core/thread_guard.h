#pragma once

#include <cstdint>
#include <thread>

#include <godot_cpp/classes/os.hpp>

namespace gdjs {

// Records the thread that owns a JSRuntime and provides fast ownership checks.
class ThreadGuard {
public:
    ThreadGuard()
        : owner_std_id_(std::this_thread::get_id()),
          owner_godot_id_(godot::OS::get_singleton()
                              ? static_cast<uint64_t>(godot::OS::get_singleton()->get_thread_caller_id())
                              : 0) {}

    bool is_owner_thread() const noexcept {
        return std::this_thread::get_id() == owner_std_id_;
    }

    int64_t get_owner_godot_thread_id() const noexcept {
        return static_cast<int64_t>(owner_godot_id_);
    }

private:
    std::thread::id owner_std_id_;
    uint64_t owner_godot_id_ = 0;
};

} // namespace gdjs
