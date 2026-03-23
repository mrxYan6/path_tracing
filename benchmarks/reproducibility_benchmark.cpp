#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"
#include "path_tracer/core/run_manifest_writer.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string_view>
#include <vector>

namespace {

struct Scenario {
    std::string sceneId;
    std::string serialRun;
    std::string autoRun;
    std::string summaryName;
    int width {0};
    int height {0};
    int spp {0};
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

std::vector<char> readBytes(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<char>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

int renderScenario(const pt::CommandContext& context,
                   const Scenario& scenario,
                   const std::string& outputName,
                   bool serial) {
    std::vector<std::string> ownedArgs {
        "--scene", scenario.sceneId,
        "--output-name", outputName,
        "--width", std::to_string(scenario.width),
        "--height", std::to_string(scenario.height),
        "--spp", std::to_string(scenario.spp),
        "--max-depth", std::to_string(scenario.maxDepth),
        "--seed", std::to_string(scenario.seed),
        "--preview",
        "--direct-light-mode", "full-mis",
    };
    if (serial) {
        ownedArgs.push_back("--threads");
        ownedArgs.push_back("1");
    }
    const std::vector<std::string_view> args = toViews(ownedArgs);
    return pt::runRenderCommand(context, args);
}

int runScenario(const pt::CommandContext& context, const Scenario& scenario) {
    const int serial = renderScenario(context, scenario, scenario.serialRun, true);
    const int automatic = renderScenario(context, scenario, scenario.autoRun, false);
    if (serial != 0 || automatic != 0) {
        return serial != 0 ? serial : automatic;
    }

    const std::filesystem::path serialExr = context.outputRoot / "runs" / scenario.serialRun / "final.exr";
    const std::filesystem::path autoExr = context.outputRoot / "runs" / scenario.autoRun / "final.exr";
    const bool deterministic = readBytes(serialExr) == readBytes(autoExr);
    const pt::RunManifest serialManifest = pt::readRunManifest(context.outputRoot / "runs" / scenario.serialRun / "run.json");
    const pt::RunManifest autoManifest = pt::readRunManifest(context.outputRoot / "runs" / scenario.autoRun / "run.json");

    const std::filesystem::path summaryPath = context.outputRoot / "benchmarks" / scenario.summaryName;
    std::ofstream out(summaryPath);
    out << "{\n";
    out << "  \"scene_id\": \"" << scenario.sceneId << "\",\n";
    out << "  \"serial_run\": \"" << scenario.serialRun << "\",\n";
    out << "  \"auto_run\": \"" << scenario.autoRun << "\",\n";
    out << "  \"serial_thread_configuration\": \"" << serialManifest.threadConfiguration << "\",\n";
    out << "  \"auto_thread_configuration\": \"" << autoManifest.threadConfiguration << "\",\n";
    out << "  \"deterministic\": " << (deterministic ? "true" : "false") << "\n";
    out << "}\n";
    return deterministic ? 0 : 2;
}

}  // namespace

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    const std::vector<Scenario> scenarios {
        {"cornell-box", "cornell_threads_serial", "cornell_threads_auto",
         "cornell-box__thread-reproducibility.json", 64, 64, 4, 4, 42},
        {"veach-mis", "veach_threads_serial", "veach_threads_auto",
         "veach-mis__thread-reproducibility.json", 64, 64, 4, 4, 42},
        {"living-room", "living_threads_serial", "living_threads_auto",
         "living-room__thread-reproducibility.json", 64, 36, 2, 4, 42},
    };

    for (const Scenario& scenario : scenarios) {
        const int result = runScenario(context, scenario);
        if (result != 0) {
            std::cerr << "reproducibility benchmark failed for " << scenario.sceneId << '\n';
            return result;
        }
    }
    return 0;
}
