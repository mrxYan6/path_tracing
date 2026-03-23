#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"
#include "path_tracer/core/run_manifest_writer.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Scenario {
    std::string sceneId;
    std::string serialRunId;
    std::string autoRunId;
    std::string baselineBenchmarkName;
    std::string serialSummaryName;
    std::string autoSummaryName;
    int width {0};
    int height {0};
    int samplesPerPixel {0};
    int maxDepth {0};
    int seed {0};
};

struct SerialReference {
    std::string source;
    std::string threadConfiguration;
    double elapsedSeconds {0.0};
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

int renderScenario(const pt::CommandContext& context,
                   const Scenario& scenario,
                   const std::string& outputName,
                   bool forceSerial) {
    std::vector<std::string> ownedArgs {
        "--scene", scenario.sceneId,
        "--output-name", outputName,
        "--width", std::to_string(scenario.width),
        "--height", std::to_string(scenario.height),
        "--spp", std::to_string(scenario.samplesPerPixel),
        "--max-depth", std::to_string(scenario.maxDepth),
        "--seed", std::to_string(scenario.seed),
        "--preview",
    };
    if (forceSerial) {
        ownedArgs.push_back("--threads");
        ownedArgs.push_back("1");
    }
    return pt::runRenderCommand(context, toViews(ownedArgs));
}

SerialReference resolveSerialReference(const pt::CommandContext& context, const Scenario& scenario) {
    const std::filesystem::path baselinePath = context.outputRoot / "benchmarks" / scenario.baselineBenchmarkName;
    if (std::filesystem::exists(baselinePath)) {
        const std::string text = readText(baselinePath);
        return {
            scenario.baselineBenchmarkName,
            extractString(text, "thread_configuration").empty() ? "single-threaded" : extractString(text, "thread_configuration"),
            extractDouble(text, "elapsed_seconds"),
        };
    }

    const int serialResult = renderScenario(context, scenario, scenario.serialRunId, true);
    if (serialResult != 0) {
        return {"", "", -1.0};
    }
    const pt::RunManifest serialManifest = pt::readRunManifest(context.outputRoot / "runs" / scenario.serialRunId / "run.json");
    return {
        scenario.serialRunId,
        serialManifest.threadConfiguration,
        serialManifest.elapsedSeconds,
    };
}

void writeSummary(const std::filesystem::path& path,
                  const Scenario& scenario,
                  const SerialReference& serialReference,
                  const pt::RunManifest& autoManifest) {
    std::ofstream out(path);
    out << "{\n";
    out << "  \"scene_id\": \"" << scenario.sceneId << "\",\n";
    out << "  \"serial_source\": \"" << serialReference.source << "\",\n";
    out << "  \"auto_run\": \"" << scenario.autoRunId << "\",\n";
    out << "  \"serial_elapsed_seconds\": " << serialReference.elapsedSeconds << ",\n";
    out << "  \"auto_elapsed_seconds\": " << autoManifest.elapsedSeconds << ",\n";
    out << "  \"serial_thread_configuration\": \"" << serialReference.threadConfiguration << "\",\n";
    out << "  \"auto_thread_configuration\": \"" << autoManifest.threadConfiguration << "\"\n";
    out << "}\n";
}

int runScenario(const pt::CommandContext& context, const Scenario& scenario) {
    const SerialReference serialReference = resolveSerialReference(context, scenario);
    if (serialReference.elapsedSeconds < 0.0) {
        return 2;
    }

    const int autoResult = renderScenario(context, scenario, scenario.autoRunId, false);
    if (autoResult != 0) {
        return autoResult;
    }

    const pt::RunManifest autoManifest = pt::readRunManifest(context.outputRoot / "runs" / scenario.autoRunId / "run.json");
    writeSummary(context.outputRoot / "benchmarks" / scenario.serialSummaryName, scenario, serialReference, autoManifest);
    writeSummary(context.outputRoot / "benchmarks" / scenario.autoSummaryName, scenario, serialReference, autoManifest);
    return 0;
}

}  // namespace

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    const std::vector<Scenario> scenarios {
        {"veach-mis",
         "veach_mt_serial_16spp",
         "veach_mt_auto_16spp",
         "veach-mis__512x512__16spp__area-mis.json",
         "veach-mis__512x512__16spp__threads-serial.json",
         "veach-mis__512x512__16spp__threads-auto.json",
         512, 512, 16, 8, 42},
        {"living-room",
         "living_mt_serial_4spp",
         "living_mt_auto_4spp",
         "living-room__640x360__4spp.json",
         "living-room__640x360__4spp__threads-serial.json",
         "living-room__640x360__4spp__threads-auto.json",
         640, 360, 4, 8, 42},
    };

    for (const Scenario& scenario : scenarios) {
        const int result = runScenario(context, scenario);
        if (result != 0) {
            return result;
        }
    }
    return 0;
}
