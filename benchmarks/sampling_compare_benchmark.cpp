#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/compare_command.h"
#include "path_tracer/cli/render_command.h"
#include "path_tracer/core/run_manifest_writer.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>
#include <vector>

namespace {

struct Scenario {
    std::string sceneId;
    std::string baselineRun;
    std::string upgradeRun;
    std::string referenceRun;
    std::string summaryName;
    int width {0};
    int height {0};
    int spp {0};
    int referenceSamplesPerPixel {0};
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

int ensureScenarioRun(const pt::CommandContext& context,
                      const Scenario& scenario,
                      const std::string& outputName,
                      const std::string& directLightMode,
                      int samplesPerPixel,
                      const std::string& benchmarkRole,
                      const std::string& referenceRunId,
                      bool strictReuse) {
    const std::filesystem::path manifestPath = context.outputRoot / "runs" / outputName / "run.json";
    if (std::filesystem::exists(manifestPath)) {
        if (!strictReuse) {
            return 0;
        }
        const pt::RunManifest manifest = pt::readRunManifest(manifestPath);
        if (manifest.sceneId == scenario.sceneId
            && manifest.width == scenario.width
            && manifest.height == scenario.height
            && manifest.samplesPerPixel == samplesPerPixel
            && manifest.maxDepth == scenario.maxDepth
            && manifest.seed == std::optional<std::uint64_t>(std::uint64_t(scenario.seed))
            && pt::toString(manifest.directLightMode) == directLightMode) {
            return 0;
        }
    }

    std::vector<std::string> ownedArgs {
        "--scene", scenario.sceneId,
        "--output-name", outputName,
        "--width", std::to_string(scenario.width),
        "--height", std::to_string(scenario.height),
        "--spp", std::to_string(samplesPerPixel),
        "--max-depth", std::to_string(scenario.maxDepth),
        "--seed", std::to_string(scenario.seed),
        "--preview",
        "--compare-group", scenario.summaryName,
        "--benchmark-role", benchmarkRole,
        "--direct-light-mode", directLightMode,
    };
    if (!referenceRunId.empty()) {
        ownedArgs.push_back("--reference-run-id");
        ownedArgs.push_back(referenceRunId);
    }
    const std::vector<std::string_view> args = toViews(ownedArgs);
    return pt::runRenderCommand(context, args);
}

int runScenario(const pt::CommandContext& context, const Scenario& scenario) {
    const int baselineResult = ensureScenarioRun(context,
                                                 scenario,
                                                 scenario.baselineRun,
                                                 "area-mis",
                                                 scenario.spp,
                                                 "baseline",
                                                 "",
                                                 true);
    const int upgradeResult = ensureScenarioRun(context,
                                                scenario,
                                                scenario.upgradeRun,
                                                "full-mis",
                                                scenario.spp,
                                                "upgrade",
                                                scenario.referenceRun,
                                                true);
    const int referenceResult = ensureScenarioRun(context,
                                                  scenario,
                                                  scenario.referenceRun,
                                                  "full-mis",
                                                  scenario.referenceSamplesPerPixel,
                                                  "reference",
                                                  "",
                                                  false);
    if (baselineResult != 0 || upgradeResult != 0 || referenceResult != 0) {
        if (baselineResult != 0) {
            return baselineResult;
        }
        return upgradeResult != 0 ? upgradeResult : referenceResult;
    }

    const std::vector<std::string> ownedCompareArgs {
        "--left", "output/runs/" + scenario.baselineRun + "/run.json",
        "--right", "output/runs/" + scenario.upgradeRun + "/run.json",
        "--reference", "output/runs/" + scenario.referenceRun + "/run.json",
    };
    const std::vector<std::string_view> compareArgs = toViews(ownedCompareArgs);
    const int compareResult = pt::runCompareCommand(context, compareArgs);
    if (compareResult != 0) {
        return compareResult;
    }

    const std::filesystem::path summaryPath = context.outputRoot / "benchmarks" / scenario.summaryName;
    std::ofstream out(summaryPath);
    out << "{\n";
    out << "  \"scene_id\": \"" << scenario.sceneId << "\",\n";
    out << "  \"baseline_run\": \"" << scenario.baselineRun << "\",\n";
    out << "  \"upgrade_run\": \"" << scenario.upgradeRun << "\",\n";
    out << "  \"reference_run\": \"" << scenario.referenceRun << "\",\n";
    out << "  \"comparison_manifest\": \"output/comparisons/" << scenario.baselineRun << "__vs__" << scenario.upgradeRun << ".json\"\n";
    out << "}\n";
    return 0;
}

}  // namespace

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    const std::vector<Scenario> scenarios {
        {"living-room", "living_room_area_8spp", "living_room_full_mis_8spp",
         "living-room_hq_fixed", "living-room__1280x720__8spp__full-mis-upgrade.json", 1280, 720, 8, 32, 8, 42},
        {"veach-mis", "veach_mis_area_16spp", "veach_mis_full_mis_16spp",
         "veach_mis_full_mis_reference", "veach-mis__512x512__16spp__full-mis-upgrade.json", 512, 512, 16, 32, 8, 42},
    };

    for (const Scenario& scenario : scenarios) {
        const int result = runScenario(context, scenario);
        if (result != 0) {
            std::cerr << "sampling comparison benchmark failed for " << scenario.sceneId << '\n';
            return result;
        }
    }
    return 0;
}
