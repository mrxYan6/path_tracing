#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace pt {

struct ComparisonManifest {
    std::string leftRunId;
    std::string rightRunId;
    std::string sceneId;
    int width {0};
    int height {0};
    int leftSamplesPerPixel {0};
    int rightSamplesPerPixel {0};
    int leftMaxDepth {0};
    int rightMaxDepth {0};
    std::optional<std::uint64_t> seed;
    bool budgetMatch {false};
    std::string leftIntegratorMode;
    std::string rightIntegratorMode;
    std::string leftDirectLightMode;
    std::string rightDirectLightMode;
    std::string leftStrategySummary;
    std::string rightStrategySummary;
    double leftElapsedSeconds {0.0};
    double rightElapsedSeconds {0.0};
    double runtimeDeltaSeconds {0.0};
    std::string qualityDeltaSummary;
    std::string structuredArtifactCheck;
    std::string result;
    std::filesystem::path leftManifestPath;
    std::filesystem::path rightManifestPath;
    std::filesystem::path leftPreviewPath;
    std::filesystem::path rightPreviewPath;
    std::filesystem::path referenceManifestPath;
    std::string referenceRunId;
};

void writeComparisonManifest(const std::filesystem::path& path, const ComparisonManifest& manifest);

}  // namespace pt
