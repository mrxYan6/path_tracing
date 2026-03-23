#pragma once

#include "path_tracer/accel/intersector.h"
#include "path_tracer/core/render_execution.h"
#include "path_tracer/core/film.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/scene/scene.h"

namespace pt {

class ProgressReporter;

class PathIntegrator {
public:
    // The active direct-light strategy is selected per render request so the
    // same integrator can execute baseline and MIS-upgrade runs.
    Film render(const Scene& scene,
                const Intersector& intersector,
                const RenderRequest& request,
                const RenderExecutionPlan& executionPlan,
                ProgressReporter* progress = nullptr) const;
};

}  // namespace pt
