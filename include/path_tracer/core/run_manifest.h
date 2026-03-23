#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "path_tracer/core/render_request.h"

namespace pt {

enum class RunStatus {
    Queued,
    Validating,
    Ready,
    Rendering,
    Succeeded,
    Failed,
    Cancelled,
};

struct ArtifactRecord {
    std::string type;
    std::filesystem::path path;
};

struct RejectedEmitterRecord {
    std::string materialName;
    std::string reason;
    int triangleCount {0};
    double totalArea {0.0};
};

struct RunManifest {
    std::string runId;
    std::string sceneId;
    std::string outputName;
    RunStatus status {RunStatus::Queued};
    int width {0};
    int height {0};
    int samplesPerPixel {0};
    int maxDepth {0};
    std::optional<std::uint64_t> seed;
    std::string compareGroup;
    IntegratorMode integratorMode {IntegratorMode::Path};
    DirectLightMode directLightMode {DirectLightMode::AreaMis};
    int eligibleEmitterCount {0};
    int rejectedEmitterCount {0};
    double elapsedSeconds {0.0};
    std::string startedAt;
    std::string completedAt;
    std::string hardwareLabel;
    std::string threadConfiguration;
    std::string supportLevel;
    std::string strategySummary;
    std::string connectionStrategySummary;
    std::string emitterStrategySummary;
    std::string environmentStrategySummary;
    std::string emissiveHitStrategySummary;
    std::string errorSummary;
    std::vector<ArtifactRecord> artifacts;
    std::vector<RejectedEmitterRecord> rejectedEmitters;
    std::string diagnostics;
};

std::string toString(RunStatus status);
RunStatus runStatusFromString(const std::string& value);

}  // namespace pt
