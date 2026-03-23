#pragma once

#include <string>

namespace pt {

struct BenchmarkRecord {
    std::string benchmarkId;
    std::string sceneId;
    std::string role;
    std::string integratorMode;
    std::string directLightMode;
    bool budgetMatch {false};
    std::string comparisonManifest;
    std::string referenceRunId;
    std::string hardwareLabel;
    std::string threadConfiguration;
    std::string supportLevel;
    std::string strategySummary;
    std::string pairedRunId;
    std::string pairedRole;
    double elapsedSeconds {0.0};
    int width {0};
    int height {0};
    int samplesPerPixel {0};
    int maxDepth {0};
    std::string notes;
};

}  // namespace pt
