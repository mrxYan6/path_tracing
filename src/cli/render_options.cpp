#include "path_tracer/cli/render_options.h"

#include <iterator>
#include <stdexcept>

namespace pt {

RenderRequest parseRenderOptions(const CommandContext& context, const std::vector<std::string_view>& args) {
    RenderRequest request;
    for (int i = 0; i < std::ssize(args); ++i) {
        const std::string_view key = args[i];
        if (key == "--scene" && i + 1 < std::ssize(args)) {
            const std::string value(args[++i]);
            if (value.ends_with(".xml")) {
                request.scenePath = value;
                request.sceneId = std::filesystem::path(value).parent_path().filename().string();
            } else {
                request.sceneId = value;
            }
        } else if (key == "--output-name" && i + 1 < std::ssize(args)) {
            request.outputName = std::string(args[++i]);
        } else if (key == "--width" && i + 1 < std::ssize(args)) {
            request.width = std::stoi(std::string(args[++i]));
        } else if (key == "--height" && i + 1 < std::ssize(args)) {
            request.height = std::stoi(std::string(args[++i]));
        } else if (key == "--spp" && i + 1 < std::ssize(args)) {
            request.samplesPerPixel = std::stoi(std::string(args[++i]));
        } else if (key == "--max-depth" && i + 1 < std::ssize(args)) {
            request.maxDepth = std::stoi(std::string(args[++i]));
        } else if (key == "--integrator" && i + 1 < std::ssize(args)) {
            request.integratorMode = integratorModeFromString(std::string(args[++i]));
        } else if (key == "--threads" && i + 1 < std::ssize(args)) {
            request.requestedThreads = std::stoi(std::string(args[++i]));
        } else if (key == "--seed" && i + 1 < std::ssize(args)) {
            request.seed = std::stoull(std::string(args[++i]));
        } else if (key == "--output-dir" && i + 1 < std::ssize(args)) {
            request.outputDir = context.outputRoot / std::string(args[++i]);
        } else if (key == "--temp-dir" && i + 1 < std::ssize(args)) {
            request.tempDir = context.tempRoot / std::string(args[++i]);
        } else if (key == "--compare-group" && i + 1 < std::ssize(args)) {
            request.compareGroup = std::string(args[++i]);
        } else if (key == "--benchmark-role" && i + 1 < std::ssize(args)) {
            request.benchmarkRole = std::string(args[++i]);
        } else if (key == "--reference-run-id" && i + 1 < std::ssize(args)) {
            request.referenceRunId = std::string(args[++i]);
        } else if (key == "--direct-light-mode" && i + 1 < std::ssize(args)) {
            request.directLightMode = directLightModeFromString(std::string(args[++i]));
            request.directLightModeExplicit = true;
        } else if (key == "--preview") {
            request.previewEnabled = true;
        } else {
            throw std::invalid_argument("invalid render argument: " + std::string(key));
        }
    }

    if (request.outputDir.empty()) {
        request.outputDir = context.outputRoot / "runs" / request.outputName;
    }
    if (request.tempDir.empty()) {
        request.tempDir = context.tempRoot / request.outputName / "scratch";
    }
    return request;
}

}  // namespace pt
