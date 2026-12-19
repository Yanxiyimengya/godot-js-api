#include "core/execution_scope.h"
#include "core/js_runtime.h"

#include <godot_cpp/classes/time.hpp>

namespace gdjs {

JSExecutionScope::JSExecutionScope(std::shared_ptr<JSRuntimeImpl> rt_impl, bool flush_jobs_on_exit)
    : rt_impl_(std::move(rt_impl)), flush_jobs_on_exit_(flush_jobs_on_exit) {
    if (!rt_impl_) {
        return;
    }
    auto &budget = rt_impl_->budget();
    if (budget.entry_depth == 0) {
        budget.timed_out = false;
        int64_t timeout_ms = rt_impl_->execution_timeout_ms();
        budget.started_usec = JSRuntimeImpl::ticks_usec();
        budget.deadline_usec = timeout_ms > 0 ?
            JSRuntimeImpl::deadline_after(budget.started_usec, static_cast<uint64_t>(timeout_ms), 1000) : 0;
    }
    ++budget.entry_depth;
}

JSExecutionScope::~JSExecutionScope() {
    if (!rt_impl_) {
        return;
    }
    auto &budget = rt_impl_->budget();
    if (budget.entry_depth > 1) {
        --budget.entry_depth;
        return;
    }

    if (flush_jobs_on_exit_) {
        drain_jobs();
    }
    rt_impl_->record_execution(JSRuntimeImpl::ticks_usec() - budget.started_usec, budget.timed_out);
    rt_impl_->deferred_queue().flush(rt_impl_->raw_runtime());
    budget.deadline_usec = 0;
    --budget.entry_depth;
    rt_impl_->flush_pending_disposals();
}

void JSExecutionScope::drain_jobs() {
    if (rt_impl_ && rt_impl_->budget().entry_depth == 1 && rt_impl_->can_auto_drain() &&
        rt_impl_->raw_runtime() && JS_IsJobPending(rt_impl_->raw_runtime())) {
        rt_impl_->drain_pending_jobs();
    }
}

bool JSExecutionScope::did_time_out() const noexcept {
    return rt_impl_ ? rt_impl_->budget().timed_out : false;
}

} // namespace gdjs
