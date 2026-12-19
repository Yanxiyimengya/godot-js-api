#pragma once

#include <algorithm>
#include <utility>
#include <vector>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/signal.hpp>

namespace gdjs {

class SignalConnections {
    using Connection = std::pair<godot::Signal, godot::Callable>;
    std::vector<Connection> connections_;

public:
    void track(const godot::Signal &signal, const godot::Callable &callback) {
        connections_.emplace_back(signal, callback);
    }
    void untrack(const godot::Signal &signal, const godot::Callable &callback) {
        auto it = std::find(connections_.begin(), connections_.end(), Connection{signal, callback});
        if (it != connections_.end()) connections_.erase(it);
    }
    size_t size() const noexcept { return connections_.size(); }

    void disconnect_all() {
        // Detach before callbacks or reference releases can reenter the registry.
        std::vector<Connection> pending;
        pending.swap(connections_);
        for (auto &[signal, callback] : pending) {
            if (signal.get_object() && signal.is_connected(callback)) signal.disconnect(callback);
        }
    }
};

} // namespace gdjs
