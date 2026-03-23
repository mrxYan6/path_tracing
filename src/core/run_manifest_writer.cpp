#include "path_tracer/core/run_manifest_writer.h"

#include <fstream>
#include <sstream>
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

std::string extractString(const std::string& text, const std::string& key) {
    const std::string pattern = "\"" + key + "\": \"";
    const auto start = text.find(pattern);
    if (start == std::string::npos) {
        return {};
    }
    const auto valueStart = start + pattern.size();
    const auto end = text.find('"', valueStart);
    return text.substr(valueStart, end - valueStart);
}

int extractInt(const std::string& text, const std::string& key) {
    const std::string pattern = "\"" + key + "\": ";
    const auto start = text.find(pattern);
    if (start == std::string::npos) {
        return 0;
    }
    const auto valueStart = start + pattern.size();
    const auto end = text.find_first_of(",\n}", valueStart);
    return std::stoi(text.substr(valueStart, end - valueStart));
}

double extractDouble(const std::string& text, const std::string& key) {
    const std::string pattern = "\"" + key + "\": ";
    const auto start = text.find(pattern);
    if (start == std::string::npos) {
        return 0.0;
    }
    const auto valueStart = start + pattern.size();
    const auto end = text.find_first_of(",\n}", valueStart);
    return std::stod(text.substr(valueStart, end - valueStart));
}

std::optional<std::uint64_t> extractOptionalU64(const std::string& text, const std::string& key) {
    const std::string pattern = "\"" + key + "\": ";
    const auto start = text.find(pattern);
    if (start == std::string::npos) {
        return std::nullopt;
    }
    const auto valueStart = start + pattern.size();
    const auto end = text.find_first_of(",\n}", valueStart);
    const std::string value = text.substr(valueStart, end - valueStart);
    if (value == "null") {
        return std::nullopt;
    }
    return std::stoull(value);
}

}  // namespace

void writeRunManifest(const std::filesystem::path& path, const RunManifest& manifest) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error("unable to write run manifest");
    }

    out << "{\n";
    out << "  \"run_id\": \"" << escapeJson(manifest.runId) << "\",\n";
    out << "  \"scene_id\": \"" << escapeJson(manifest.sceneId) << "\",\n";
    out << "  \"output_name\": \"" << escapeJson(manifest.outputName) << "\",\n";
    out << "  \"status\": \"" << escapeJson(toString(manifest.status)) << "\",\n";
    out << "  \"width\": " << manifest.width << ",\n";
    out << "  \"height\": " << manifest.height << ",\n";
    out << "  \"samples_per_pixel\": " << manifest.samplesPerPixel << ",\n";
    out << "  \"max_depth\": " << manifest.maxDepth << ",\n";
    out << "  \"seed\": " << (manifest.seed.has_value() ? std::to_string(manifest.seed.value()) : "null") << ",\n";
    out << "  \"compare_group\": \"" << escapeJson(manifest.compareGroup) << "\",\n";
    out << "  \"integrator_mode\": \"" << escapeJson(toString(manifest.integratorMode)) << "\",\n";
    out << "  \"direct_light_mode\": \"" << escapeJson(toString(manifest.directLightMode)) << "\",\n";
    out << "  \"eligible_emitter_count\": " << manifest.eligibleEmitterCount << ",\n";
    out << "  \"rejected_emitter_count\": " << manifest.rejectedEmitterCount << ",\n";
    out << "  \"elapsed_seconds\": " << manifest.elapsedSeconds << ",\n";
    out << "  \"started_at\": \"" << escapeJson(manifest.startedAt) << "\",\n";
    out << "  \"completed_at\": \"" << escapeJson(manifest.completedAt) << "\",\n";
    out << "  \"hardware_label\": \"" << escapeJson(manifest.hardwareLabel) << "\",\n";
    out << "  \"thread_configuration\": \"" << escapeJson(manifest.threadConfiguration) << "\",\n";
    out << "  \"support_level\": \"" << escapeJson(manifest.supportLevel) << "\",\n";
    out << "  \"strategy_summary\": \"" << escapeJson(manifest.strategySummary) << "\",\n";
    out << "  \"connection_strategy_summary\": \"" << escapeJson(manifest.connectionStrategySummary) << "\",\n";
    out << "  \"emitter_strategy_summary\": \"" << escapeJson(manifest.emitterStrategySummary) << "\",\n";
    out << "  \"environment_strategy_summary\": \"" << escapeJson(manifest.environmentStrategySummary) << "\",\n";
    out << "  \"emissive_hit_strategy_summary\": \"" << escapeJson(manifest.emissiveHitStrategySummary) << "\",\n";
    out << "  \"error_summary\": \"" << escapeJson(manifest.errorSummary) << "\",\n";
    out << "  \"diagnostics\": \"" << escapeJson(manifest.diagnostics) << "\",\n";
    out << "  \"rejected_emitters\": [\n";
    for (int i = 0; i < int(manifest.rejectedEmitters.size()); ++i) {
        const RejectedEmitterRecord& emitter = manifest.rejectedEmitters[i];
        out << "    {\"material_name\": \"" << escapeJson(emitter.materialName)
            << "\", \"reason\": \"" << escapeJson(emitter.reason)
            << "\", \"triangle_count\": " << emitter.triangleCount
            << ", \"total_area\": " << emitter.totalArea << "}";
        out << (i + 1 == int(manifest.rejectedEmitters.size()) ? "\n" : ",\n");
    }
    out << "  ],\n";
    out << "  \"artifacts\": [\n";
    for (int i = 0; i < int(manifest.artifacts.size()); ++i) {
        const ArtifactRecord& artifact = manifest.artifacts[i];
        out << "    {\"type\": \"" << escapeJson(artifact.type) << "\", \"path\": \""
            << escapeJson(artifact.path.generic_string()) << "\"}";
        out << (i + 1 == int(manifest.artifacts.size()) ? "\n" : ",\n");
    }
    out << "  ]\n";
    out << "}\n";
}

RunManifest readRunManifest(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("unable to read run manifest");
    }
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string text = buffer.str();

    RunManifest manifest;
    manifest.runId = extractString(text, "run_id");
    manifest.sceneId = extractString(text, "scene_id");
    manifest.outputName = extractString(text, "output_name");
    manifest.status = runStatusFromString(extractString(text, "status"));
    manifest.width = extractInt(text, "width");
    manifest.height = extractInt(text, "height");
    manifest.samplesPerPixel = extractInt(text, "samples_per_pixel");
    manifest.maxDepth = extractInt(text, "max_depth");
    manifest.seed = extractOptionalU64(text, "seed");
    manifest.compareGroup = extractString(text, "compare_group");
    const std::string integratorMode = extractString(text, "integrator_mode");
    manifest.integratorMode = integratorMode.empty() ? IntegratorMode::Path : integratorModeFromString(integratorMode);
    const std::string directLightMode = extractString(text, "direct_light_mode");
    manifest.directLightMode = directLightMode.empty() ? DirectLightMode::AreaMis : directLightModeFromString(directLightMode);
    manifest.eligibleEmitterCount = extractInt(text, "eligible_emitter_count");
    manifest.rejectedEmitterCount = extractInt(text, "rejected_emitter_count");
    manifest.elapsedSeconds = extractDouble(text, "elapsed_seconds");
    manifest.startedAt = extractString(text, "started_at");
    manifest.completedAt = extractString(text, "completed_at");
    manifest.hardwareLabel = extractString(text, "hardware_label");
    manifest.threadConfiguration = extractString(text, "thread_configuration");
    manifest.supportLevel = extractString(text, "support_level");
    manifest.strategySummary = extractString(text, "strategy_summary");
    manifest.connectionStrategySummary = extractString(text, "connection_strategy_summary");
    manifest.emitterStrategySummary = extractString(text, "emitter_strategy_summary");
    manifest.environmentStrategySummary = extractString(text, "environment_strategy_summary");
    manifest.emissiveHitStrategySummary = extractString(text, "emissive_hit_strategy_summary");
    manifest.errorSummary = extractString(text, "error_summary");
    manifest.diagnostics = extractString(text, "diagnostics");
    return manifest;
}

void writeBenchmarkRecord(const std::filesystem::path& path, const BenchmarkRecord& record) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error("unable to write benchmark record");
    }
    out << "{\n";
    out << "  \"benchmark_id\": \"" << escapeJson(record.benchmarkId) << "\",\n";
    out << "  \"scene_id\": \"" << escapeJson(record.sceneId) << "\",\n";
    out << "  \"role\": \"" << escapeJson(record.role) << "\",\n";
    out << "  \"integrator_mode\": \"" << escapeJson(record.integratorMode) << "\",\n";
    out << "  \"direct_light_mode\": \"" << escapeJson(record.directLightMode) << "\",\n";
    out << "  \"budget_match\": " << (record.budgetMatch ? "true" : "false") << ",\n";
    out << "  \"comparison_manifest\": \"" << escapeJson(record.comparisonManifest) << "\",\n";
    out << "  \"reference_run_id\": \"" << escapeJson(record.referenceRunId) << "\",\n";
    out << "  \"hardware_label\": \"" << escapeJson(record.hardwareLabel) << "\",\n";
    out << "  \"thread_configuration\": \"" << escapeJson(record.threadConfiguration) << "\",\n";
    out << "  \"support_level\": \"" << escapeJson(record.supportLevel) << "\",\n";
    out << "  \"strategy_summary\": \"" << escapeJson(record.strategySummary) << "\",\n";
    out << "  \"paired_run_id\": \"" << escapeJson(record.pairedRunId) << "\",\n";
    out << "  \"paired_role\": \"" << escapeJson(record.pairedRole) << "\",\n";
    out << "  \"elapsed_seconds\": " << record.elapsedSeconds << ",\n";
    out << "  \"width\": " << record.width << ",\n";
    out << "  \"height\": " << record.height << ",\n";
    out << "  \"samples_per_pixel\": " << record.samplesPerPixel << ",\n";
    out << "  \"max_depth\": " << record.maxDepth << ",\n";
    out << "  \"notes\": \"" << escapeJson(record.notes) << "\"\n";
    out << "}\n";
}

}  // namespace pt
