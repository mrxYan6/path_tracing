#pragma once

#include "path_tracer/accel/intersector.h"
#include "path_tracer/core/film.h"
#include "path_tracer/core/render_execution.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/scene/scene.h"

namespace pt {

class ProgressReporter;

class BidirectionalPathIntegrator {
public:
    // BDPT keeps the existing camera path estimator and adds finite-emitter
    // light subpaths plus connectible vertex pairs on top of it.
    Film render(const Scene& scene,
                const Intersector& intersector,
                const RenderRequest& request,
                const RenderExecutionPlan& executionPlan,
                ProgressReporter* progress = nullptr) const;
};

}  // namespace pt
