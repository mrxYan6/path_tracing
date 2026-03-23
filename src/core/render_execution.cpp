#include "path_tracer/core/render_execution.h"

#include <algorithm>
#include <thread>

namespace pt {

bool RenderExecutionPlan::parallel() const {
    return effectiveThreads > 1;
}

int detectHardwareThreadCount() {
    const unsigned int count = std::thread::hardware_concurrency();
    return count == 0U ? 1 : int(count);
}

RenderExecutionPlan resolveRenderExecution(const RenderRequest& request) {
    RenderExecutionPlan plan;
    plan.availableHardwareThreads = detectHardwareThreadCount();
    plan.totalRows = std::max(1, request.height);
    plan.autoSelected = !request.requestedThreads.has_value();
    plan.requestedThreadCount = request.requestedThreads.value_or(plan.availableHardwareThreads);

    int requested = std::max(1, plan.requestedThreadCount);
    if (plan.autoSelected) {
        requested = plan.availableHardwareThreads;
    }

    plan.effectiveThreads = std::max(1, std::min({requested, plan.availableHardwareThreads, plan.totalRows}));
    if (plan.autoSelected) {
        plan.threadConfigurationLabel = "auto-effective-" + std::to_string(plan.effectiveThreads)
            + "-hardware-" + std::to_string(plan.availableHardwareThreads);
    } else {
        plan.threadConfigurationLabel = "fixed-" + std::to_string(plan.requestedThreadCount)
            + "-effective-" + std::to_string(plan.effectiveThreads);
    }
    return plan;
}

}  // namespace pt
