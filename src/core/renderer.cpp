#include "path_tracer/core/renderer.h"

#include "path_tracer/accel/intersector.h"
#include "path_tracer/integrator/bidirectional_path_integrator.h"
#include "path_tracer/integrator/path_integrator.h"

#include <stdexcept>

namespace pt {

Film Renderer::render(const Scene& scene,
                      const Intersector& intersector,
                      const RenderRequest& request,
                      ProgressReporter* progress) const {
    const auto errors = request.validate();
    if (!errors.empty()) {
        throw std::runtime_error("invalid render request: " + errors.front());
    }
    if (scene.triangles.empty()) {
        throw std::runtime_error("scene contains no triangles after loading");
    }
    const RenderExecutionPlan executionPlan = resolveRenderExecution(request);
    if (request.integratorMode == IntegratorMode::Bdpt) {
        BidirectionalPathIntegrator integrator;
        return integrator.render(scene, intersector, request, executionPlan, progress);
    }

    PathIntegrator integrator;
    return integrator.render(scene, intersector, request, executionPlan, progress);
}

}  // namespace pt
