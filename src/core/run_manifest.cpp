#include "path_tracer/core/run_manifest.h"

#include <stdexcept>

namespace pt {

std::string toString(RunStatus status) {
    switch (status) {
    case RunStatus::Queued: return "queued";
    case RunStatus::Validating: return "validating";
    case RunStatus::Ready: return "ready";
    case RunStatus::Rendering: return "rendering";
    case RunStatus::Succeeded: return "succeeded";
    case RunStatus::Failed: return "failed";
    case RunStatus::Cancelled: return "cancelled";
    }
    return "unknown";
}

RunStatus runStatusFromString(const std::string& value) {
    if (value == "queued") return RunStatus::Queued;
    if (value == "validating") return RunStatus::Validating;
    if (value == "ready") return RunStatus::Ready;
    if (value == "rendering") return RunStatus::Rendering;
    if (value == "succeeded") return RunStatus::Succeeded;
    if (value == "failed") return RunStatus::Failed;
    if (value == "cancelled") return RunStatus::Cancelled;
    throw std::invalid_argument("unknown run status: " + value);
}


}  // namespace pt
