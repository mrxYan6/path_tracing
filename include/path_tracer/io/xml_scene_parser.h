#pragma once

#include "path_tracer/scene/scene.h"

#include <filesystem>

namespace pt {

struct SceneDescription {
    Camera camera;
    std::vector<LightBinding> lights;
};

SceneDescription parseSceneDescription(const std::filesystem::path& xmlPath);

}  // namespace pt
