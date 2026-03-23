#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/compare_command.h"
#include "path_tracer/cli/render_command.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/core/run_manifest_writer.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct QualityScenario {
    std::string sceneArg;
    std::string sceneId;
    std::string pathRun;
    std::string bdptRun;
    std::string referenceRun;
    std::string summaryName;
    int width {0};
    int height {0};
    int samplesPerPixel {0};
    int referenceSamplesPerPixel {0};
    int maxDepth {0};
    int seed {0};
};

struct CompatibilityScenario {
    std::string sceneArg;
    std::string sceneId;
    std::string pathRun;
    std::string bdptRun;
    std::string summaryName;
    int width {0};
    int height {0};
    int samplesPerPixel {0};
    int maxDepth {0};
    int seed {0};
};

std::vector<std::string_view> toViews(const std::vector<std::string>& owned) {
    std::vector<std::string_view> views;
    views.reserve(owned.size());
    for (const std::string& value : owned) {
        views.push_back(value);
    }
    return views;
}

std::string readText(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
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

bool manifestMatches(const pt::RunManifest& manifest,
                     const std::string& sceneId,
                     int width,
                     int height,
                     int samplesPerPixel,
                     int maxDepth,
                     int seed,
                     pt::IntegratorMode integratorMode,
                     std::optional<pt::DirectLightMode> directLightMode) {
    if (manifest.sceneId != sceneId
        || manifest.width != width
        || manifest.height != height
        || manifest.samplesPerPixel != samplesPerPixel
        || manifest.maxDepth != maxDepth
        || manifest.seed != std::optional<std::uint64_t>(std::uint64_t(seed))
        || manifest.integratorMode != integratorMode) {
        return false;
    }
    if (directLightMode.has_value()) {
        return manifest.directLightMode == directLightMode.value();
    }
    return true;
}

int ensureRun(const pt::CommandContext& context,
              const std::string& sceneArg,
              const std::string& sceneId,
              const std::string& outputName,
              int width,
              int height,
              int samplesPerPixel,
              int maxDepth,
              int seed,
              pt::IntegratorMode integratorMode,
              std::optional<pt::DirectLightMode> directLightMode,
              const std::string& compareGroup,
              const std::string& benchmarkRole,
              const std::string& referenceRunId) {
    const std::filesystem::path manifestPath = context.outputRoot / "runs" / outputName / "run.json";
    if (std::filesystem::exists(manifestPath)) {
        const pt::RunManifest manifest = pt::readRunManifest(manifestPath);
        if (manifestMatches(manifest,
                            sceneId,
                            width,
                            height,
                            samplesPerPixel,
                            maxDepth,
                            seed,
                            integratorMode,
                            directLightMode)) {
            return 0;
        }
    }

    std::vector<std::string> ownedArgs {
        "--scene", sceneArg,
        "--output-name", outputName,
        "--width", std::to_string(width),
        "--height", std::to_string(height),
        "--spp", std::to_string(samplesPerPixel),
        "--max-depth", std::to_string(maxDepth),
        "--seed", std::to_string(seed),
        "--integrator", pt::toString(integratorMode),
        "--preview",
        "--compare-group", compareGroup,
        "--benchmark-role", benchmarkRole,
    };
    if (directLightMode.has_value()) {
        ownedArgs.push_back("--direct-light-mode");
        ownedArgs.push_back(pt::toString(directLightMode.value()));
    }
    if (!referenceRunId.empty()) {
        ownedArgs.push_back("--reference-run-id");
        ownedArgs.push_back(referenceRunId);
    }
    return pt::runRenderCommand(context, toViews(ownedArgs));
}

int writeQualitySummary(const pt::CommandContext& context, const QualityScenario& scenario) {
    const pt::RunManifest pathManifest = pt::readRunManifest(context.outputRoot / "runs" / scenario.pathRun / "run.json");
    const pt::RunManifest bdptManifest = pt::readRunManifest(context.outputRoot / "runs" / scenario.bdptRun / "run.json");
    const std::filesystem::path comparisonPath = context.outputRoot / "comparisons"
        / (scenario.pathRun + "__vs__" + scenario.bdptRun + ".json");
    const std::string comparisonText = readText(comparisonPath);

    std::ofstream out(context.outputRoot / "benchmarks" / scenario.summaryName);
    out << "{\n";
    out << "  \"scene_id\": \"" << scenario.sceneId << "\",\n";
    out << "  \"path_run\": \"" << scenario.pathRun << "\",\n";
    out << "  \"bdpt_run\": \"" << scenario.bdptRun << "\",\n";
    out << "  \"reference_run\": \"" << scenario.referenceRun << "\",\n";
    out << "  \"comparison_manifest\": \"output/comparisons/" << scenario.pathRun << "__vs__" << scenario.bdptRun << ".json\",\n";
    out << "  \"comparison_result\": \"" << extractString(comparisonText, "result") << "\",\n";
    out << "  \"quality_delta_summary\": \"" << extractString(comparisonText, "quality_delta_summary") << "\",\n";
    out << "  \"path_integrator_mode\": \"" << pt::toString(pathManifest.integratorMode) << "\",\n";
    out << "  \"bdpt_integrator_mode\": \"" << pt::toString(bdptManifest.integratorMode) << "\",\n";
    out << "  \"path_support_level\": \"" << pathManifest.supportLevel << "\",\n";
    out << "  \"bdpt_support_level\": \"" << bdptManifest.supportLevel << "\"\n";
    out << "}\n";
    return 0;
}

int writeCompatibilitySummary(const pt::CommandContext& context, const CompatibilityScenario& scenario) {
    const pt::RunManifest pathManifest = pt::readRunManifest(context.outputRoot / "runs" / scenario.pathRun / "run.json");
    const pt::RunManifest bdptManifest = pt::readRunManifest(context.outputRoot / "runs" / scenario.bdptRun / "run.json");
    const std::filesystem::path comparisonPath = context.outputRoot / "comparisons"
        / (scenario.pathRun + "__vs__" + scenario.bdptRun + ".json");
    const std::string comparisonText = readText(comparisonPath);

    std::ofstream out(context.outputRoot / "benchmarks" / scenario.summaryName);
    out << "{\n";
    out << "  \"scene_id\": \"" << scenario.sceneId << "\",\n";
    out << "  \"path_run\": \"" << scenario.pathRun << "\",\n";
    out << "  \"bdpt_run\": \"" << scenario.bdptRun << "\",\n";
    out << "  \"comparison_manifest\": \"output/comparisons/" << scenario.pathRun << "__vs__" << scenario.bdptRun << ".json\",\n";
    out << "  \"comparison_result\": \"" << extractString(comparisonText, "result") << "\",\n";
    out << "  \"quality_delta_summary\": \"" << extractString(comparisonText, "quality_delta_summary") << "\",\n";
    out << "  \"path_elapsed_seconds\": " << pathManifest.elapsedSeconds << ",\n";
    out << "  \"bdpt_elapsed_seconds\": " << bdptManifest.elapsedSeconds << ",\n";
    out << "  \"path_support_level\": \"" << pathManifest.supportLevel << "\",\n";
    out << "  \"bdpt_support_level\": \"" << bdptManifest.supportLevel << "\"\n";
    out << "}\n";
    return 0;
}

int runQualityScenario(const pt::CommandContext& context, const QualityScenario& scenario) {
    const std::string compareGroup = scenario.sceneId + "__bdpt-quality";
    const int pathResult = ensureRun(context,
                                     scenario.sceneArg,
                                     scenario.sceneId,
                                     scenario.pathRun,
                                     scenario.width,
                                     scenario.height,
                                     scenario.samplesPerPixel,
                                     scenario.maxDepth,
                                     scenario.seed,
                                     pt::IntegratorMode::Path,
                                     pt::DirectLightMode::FullMis,
                                     compareGroup,
                                     "baseline",
                                     "");
    const int bdptResult = ensureRun(context,
                                     scenario.sceneArg,
                                     scenario.sceneId,
                                     scenario.bdptRun,
                                     scenario.width,
                                     scenario.height,
                                     scenario.samplesPerPixel,
                                     scenario.maxDepth,
                                     scenario.seed,
                                     pt::IntegratorMode::Bdpt,
                                     std::nullopt,
                                     compareGroup,
                                     "upgrade",
                                     scenario.referenceRun);
    const int referenceResult = ensureRun(context,
                                          scenario.sceneArg,
                                          scenario.sceneId,
                                          scenario.referenceRun,
                                          scenario.width,
                                          scenario.height,
                                          scenario.referenceSamplesPerPixel,
                                          scenario.maxDepth,
                                          scenario.seed,
                                          pt::IntegratorMode::Bdpt,
                                          std::nullopt,
                                          compareGroup,
                                          "reference",
                                          "");
    if (pathResult != 0 || bdptResult != 0 || referenceResult != 0) {
        return pathResult != 0 ? pathResult : (bdptResult != 0 ? bdptResult : referenceResult);
    }

    const std::vector<std::string> ownedCompareArgs {
        "--left", "output/runs/" + scenario.pathRun + "/run.json",
        "--right", "output/runs/" + scenario.bdptRun + "/run.json",
        "--reference", "output/runs/" + scenario.referenceRun + "/run.json",
    };
    const int compareResult = pt::runCompareCommand(context, toViews(ownedCompareArgs));
    if (compareResult != 0) {
        return compareResult;
    }
    return writeQualitySummary(context, scenario);
}

int runCompatibilityScenario(const pt::CommandContext& context, const CompatibilityScenario& scenario) {
    const std::string compareGroup = scenario.sceneId + "__bdpt-compat";
    const int pathResult = ensureRun(context,
                                     scenario.sceneArg,
                                     scenario.sceneId,
                                     scenario.pathRun,
                                     scenario.width,
                                     scenario.height,
                                     scenario.samplesPerPixel,
                                     scenario.maxDepth,
                                     scenario.seed,
                                     pt::IntegratorMode::Path,
                                     pt::DirectLightMode::FullMis,
                                     compareGroup,
                                     "baseline",
                                     "");
    const int bdptResult = ensureRun(context,
                                     scenario.sceneArg,
                                     scenario.sceneId,
                                     scenario.bdptRun,
                                     scenario.width,
                                     scenario.height,
                                     scenario.samplesPerPixel,
                                     scenario.maxDepth,
                                     scenario.seed,
                                     pt::IntegratorMode::Bdpt,
                                     std::nullopt,
                                     compareGroup,
                                     "upgrade",
                                     "");
    if (pathResult != 0 || bdptResult != 0) {
        return pathResult != 0 ? pathResult : bdptResult;
    }

    const std::vector<std::string> ownedCompareArgs {
        "--left", "output/runs/" + scenario.pathRun + "/run.json",
        "--right", "output/runs/" + scenario.bdptRun + "/run.json",
    };
    const int compareResult = pt::runCompareCommand(context, toViews(ownedCompareArgs));
    if (compareResult != 0) {
        return compareResult;
    }
    return writeCompatibilitySummary(context, scenario);
}

}  // namespace

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    const std::filesystem::path corridorScene = context.repoRoot / "tests" / "fixtures" / "scenes" / "bdpt-corridor" / "scene.xml";
    const std::vector<QualityScenario> qualityScenarios {
        {"veach-mis",
         "veach-mis",
         "veach_bdpt_benchmark_path_16spp",
         "veach_bdpt_benchmark_bdpt_16spp",
         "veach_bdpt_benchmark_reference_32spp",
         "veach-mis__512x512__16spp__bdpt-vs-path.json",
         512, 512, 16, 32, 8, 42},
        {corridorScene.string(),
         "bdpt-corridor",
         "corridor_bdpt_benchmark_path_16spp",
         "corridor_bdpt_benchmark_bdpt_16spp",
         "corridor_bdpt_benchmark_reference_32spp",
         "bdpt-corridor__128x128__16spp__bdpt-vs-path.json",
         128, 128, 16, 32, 8, 42},
    };
    const CompatibilityScenario compatibility {
        "cornell-box",
        "cornell-box",
        "cornell_bdpt_compat_path_64spp",
        "cornell_bdpt_compat_bdpt_64spp",
        "cornell-box__512x512__64spp__bdpt-compat.json",
        512, 512, 64, 8, 42,
    };

    for (const QualityScenario& scenario : qualityScenarios) {
        const int result = runQualityScenario(context, scenario);
        if (result != 0) {
            std::cerr << "bdpt quality benchmark failed for " << scenario.sceneId << '\n';
            return result;
        }
    }

    const int compatibilityResult = runCompatibilityScenario(context, compatibility);
    if (compatibilityResult != 0) {
        std::cerr << "bdpt compatibility benchmark failed for " << compatibility.sceneId << '\n';
        return compatibilityResult;
    }
    return 0;
}
