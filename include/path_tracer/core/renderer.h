#pragma once

#include "path_tracer/core/render_execution.h"
#include "path_tracer/core/film.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/scene/scene.h"

namespace pt {

class Intersector;
class ProgressReporter;

class Renderer {
public:
    Film render(const Scene& scene,
                const Intersector& intersector,
                const RenderRequest& request,
                ProgressReporter* progress = nullptr) const;
};

}  // namespace pt
