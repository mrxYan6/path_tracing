#pragma once

#include "path_tracer/scene/scene.h"

#include <filesystem>

namespace pt {

enum class TextureUsage {
    color,
    scalar,
};

std::filesystem::path resolveTextureAssetPath(const std::filesystem::path& requestedPath,
                                              TextureUsage usage);
TextureImage loadTextureImage(const std::filesystem::path& path, TextureUsage usage);

}  // namespace pt
