#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace pt {

enum class IntegratorMode {
    Path,
    Bdpt,
};

enum class DirectLightMode {
    BsdfOnly,
    AreaMis,
    FullMis,
};

std::string toString(IntegratorMode mode);
IntegratorMode integratorModeFromString(const std::string& value);
std::string toString(DirectLightMode mode);
DirectLightMode directLightModeFromString(const std::string& value);

struct RenderRequest {
    std::string sceneId;
    std::filesystem::path scenePath;
    std::string outputName;
    std::filesystem::path outputDir;
    std::filesystem::path tempDir;
    int width {512};
    int height {512};
    int samplesPerPixel {64};
    int maxDepth {8};
    IntegratorMode integratorMode {IntegratorMode::Path};
    std::optional<int> requestedThreads;
    bool previewEnabled {false};
    std::optional<std::uint64_t> seed;
    std::string compareGroup;
    std::string benchmarkRole;
    std::string referenceRunId;
    DirectLightMode directLightMode {DirectLightMode::AreaMis};
    bool directLightModeExplicit {false};

    [[nodiscard]] std::vector<std::string> validate() const;
};

bool pathResidesWithin(const std::filesystem::path& root, const std::filesystem::path& candidate);

}  // namespace pt
