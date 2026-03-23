#pragma once

#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/io/obj_mtl_loader.h"
#include "path_tracer/io/xml_scene_parser.h"
#include "path_tracer/scene/scene.h"

#include <filesystem>
#include <vector>

namespace pt {

struct SceneValidationReport {
    std::string sceneId;
    std::filesystem::path sceneRoot;
    std::filesystem::path xmlPath;
    std::filesystem::path objPath;
    std::filesystem::path mtlPath;
    SceneDescription description;
    SceneGeometry geometry;
    std::vector<std::string> warnings;
};

[[nodiscard]] SamplingStrategyState classifyEmitterStrategy(const Scene& scene);
[[nodiscard]] SamplingStrategyState classifyEnvironmentStrategy(const Scene& scene);
[[nodiscard]] SamplingStrategyState classifyEmissiveHitStrategy(const Scene& scene);

SceneValidationReport validateSceneRequest(const CommandContext& context, RenderRequest& request);
Scene buildScene(const SceneValidationReport& report);

}  // namespace pt
