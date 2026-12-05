#pragma once

#include <cstdint>
#include <memory>

namespace gdjs {

class JSRuntimeImpl;

struct ExecutionBudget {
    uint32_t entry_depth = 0;
    uint64_t deadline_usec = 0;
    uint64_t started_usec = 0;
    bool timed_out = false;
};

// RAII scope for entering JS execution on the owner thread.
// Holds a shared_ptr to JSRuntimeImpl so host callbacks calling dispose() or dropping
// external refs cannot destroy the VM while JS frames are still on the C++ call stack.
class JSExecutionScope {
public:
    explicit JSExecutionScope(std::shared_ptr<JSRuntimeImpl> rt_impl, bool flush_jobs_on_exit = true);
    ~JSExecutionScope();

    JSExecutionScope(const JSExecutionScope &) = delete;
    JSExecutionScope &operator=(const JSExecutionScope &) = delete;

    bool did_time_out() const noexcept;
    void drain_jobs();

private:
    std::shared_ptr<JSRuntimeImpl> rt_impl_;
    bool flush_jobs_on_exit_ = true;
};

} // namespace gdjs
