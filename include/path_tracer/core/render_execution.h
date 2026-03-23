#pragma once

#include "path_tracer/core/render_request.h"

#include <string>

namespace pt {

struct RenderExecutionPlan {
    int availableHardwareThreads {1};
    int effectiveThreads {1};
    int totalRows {0};
    bool autoSelected {true};
    int requestedThreadCount {0};
    std::string threadConfigurationLabel {"fixed-1-effective-1"};

    [[nodiscard]] bool parallel() const;
};

[[nodiscard]] int detectHardwareThreadCount();
[[nodiscard]] RenderExecutionPlan resolveRenderExecution(const RenderRequest& request);

}  // namespace pt
