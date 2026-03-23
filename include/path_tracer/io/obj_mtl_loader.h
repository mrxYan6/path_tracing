#pragma once

#include "path_tracer/scene/scene.h"

#include <filesystem>

namespace pt {

struct SceneGeometry {
    std::vector<Triangle> triangles;
    std::unordered_map<std::string, Material> materials;
    std::vector<std::filesystem::path> textures;
};

SceneGeometry loadSceneGeometry(const std::filesystem::path& objPath, const std::filesystem::path& mtlPath);

}  // namespace pt
