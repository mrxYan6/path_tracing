#include "path_tracer/core/comparison_manifest.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace pt {

namespace {

std::string escapeJson(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size());
    for (char ch : value) {
        switch (ch) {
        case '\\': escaped += "\\\\"; break;
        case '"': escaped += "\\\""; break;
        case '\n': escaped += "\\n"; break;
        default: escaped += ch; break;
        }
    }
    return escaped;
}

}  // namespace

void writeComparisonManifest(const std::filesystem::path& path, const ComparisonManifest& manifest) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error("unable to write comparison manifest");
    }

    out << "{\n";
    out << "  \"left_run_id\": \"" << escapeJson(manifest.leftRunId) << "\",\n";
    out << "  \"right_run_id\": \"" << escapeJson(manifest.rightRunId) << "\",\n";
    out << "  \"scene_id\": \"" << escapeJson(manifest.sceneId) << "\",\n";
    out << "  \"width\": " << manifest.width << ",\n";
    out << "  \"height\": " << manifest.height << ",\n";
    out << "  \"left_samples_per_pixel\": " << manifest.leftSamplesPerPixel << ",\n";
    out << "  \"right_samples_per_pixel\": " << manifest.rightSamplesPerPixel << ",\n";
    out << "  \"left_max_depth\": " << manifest.leftMaxDepth << ",\n";
    out << "  \"right_max_depth\": " << manifest.rightMaxDepth << ",\n";
    out << "  \"seed\": " << (manifest.seed.has_value() ? std::to_string(manifest.seed.value()) : "null") << ",\n";
    out << "  \"budget_match\": " << (manifest.budgetMatch ? "true" : "false") << ",\n";
    out << "  \"left_integrator_mode\": \"" << escapeJson(manifest.leftIntegratorMode) << "\",\n";
    out << "  \"right_integrator_mode\": \"" << escapeJson(manifest.rightIntegratorMode) << "\",\n";
    out << "  \"left_direct_light_mode\": \"" << escapeJson(manifest.leftDirectLightMode) << "\",\n";
    out << "  \"right_direct_light_mode\": \"" << escapeJson(manifest.rightDirectLightMode) << "\",\n";
    out << "  \"left_strategy_summary\": \"" << escapeJson(manifest.leftStrategySummary) << "\",\n";
    out << "  \"right_strategy_summary\": \"" << escapeJson(manifest.rightStrategySummary) << "\",\n";
    out << "  \"left_elapsed_seconds\": " << manifest.leftElapsedSeconds << ",\n";
    out << "  \"right_elapsed_seconds\": " << manifest.rightElapsedSeconds << ",\n";
    out << "  \"runtime_delta_seconds\": " << manifest.runtimeDeltaSeconds << ",\n";
    out << "  \"quality_delta_summary\": \"" << escapeJson(manifest.qualityDeltaSummary) << "\",\n";
    out << "  \"structured_artifact_check\": \"" << escapeJson(manifest.structuredArtifactCheck) << "\",\n";
    out << "  \"result\": \"" << escapeJson(manifest.result) << "\",\n";
    out << "  \"left_manifest_path\": \"" << escapeJson(manifest.leftManifestPath.generic_string()) << "\",\n";
    out << "  \"right_manifest_path\": \"" << escapeJson(manifest.rightManifestPath.generic_string()) << "\",\n";
    out << "  \"left_preview_path\": \"" << escapeJson(manifest.leftPreviewPath.generic_string()) << "\",\n";
    out << "  \"right_preview_path\": \"" << escapeJson(manifest.rightPreviewPath.generic_string()) << "\",\n";
    out << "  \"reference_manifest_path\": \"" << escapeJson(manifest.referenceManifestPath.generic_string()) << "\",\n";
    out << "  \"reference_run_id\": \"" << escapeJson(manifest.referenceRunId) << "\"\n";
    out << "}\n";
}

}  // namespace pt
