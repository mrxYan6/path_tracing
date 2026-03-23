#include "scene_fixture.h"

#include <stdexcept>

namespace test_support {

std::filesystem::path repoRoot() {
    std::filesystem::path current = std::filesystem::current_path();
    while (!current.empty()) {
        if (std::filesystem::exists(current / "specs") && std::filesystem::exists(current / ".specify")) {
            return current;
        }
        current = current.parent_path();
    }
    throw std::runtime_error("unable to locate repository root");
}

std::filesystem::path sceneRoot(const std::string& sceneId) {
    return repoRoot() / "example-scenes-cg25" / "example-scenes-cg25" / sceneId;
}

std::filesystem::path sceneXml(const std::string& sceneId) {
    return sceneRoot(sceneId) / "scene.xml";
}

std::filesystem::path sceneObj(const std::string& sceneId) {
    return sceneRoot(sceneId) / "scene.obj";
}

std::filesystem::path sceneMtl(const std::string& sceneId) {
    return sceneRoot(sceneId) / "scene.mtl";
}

std::filesystem::path runDir(const std::string& outputName) {
    return repoRoot() / "output" / "runs" / outputName;
}

std::filesystem::path runManifest(const std::string& outputName) {
    return runDir(outputName) / "run.json";
}

std::vector<std::string> renderArgs(const std::string& sceneId,
                                    const std::string& outputName,
                                    int width,
                                    int height,
                                    int samplesPerPixel,
                                    int maxDepth,
                                    int seed,
                                    const std::string& directLightMode,
                                    const std::string& integratorMode,
                                    std::optional<int> threads,
                                    bool preview,
                                    const std::string& compareGroup) {
    std::vector<std::string> args {
        "--scene", sceneId,
        "--output-name", outputName,
        "--width", std::to_string(width),
        "--height", std::to_string(height),
        "--spp", std::to_string(samplesPerPixel),
        "--max-depth", std::to_string(maxDepth),
        "--seed", std::to_string(seed),
        "--integrator", integratorMode,
    };
    if (integratorMode == "path" && !directLightMode.empty()) {
        args.push_back("--direct-light-mode");
        args.push_back(directLightMode);
    }
    if (threads.has_value()) {
        args.push_back("--threads");
        args.push_back(std::to_string(threads.value()));
    }
    if (preview) {
        args.push_back("--preview");
    }
    if (!compareGroup.empty()) {
        args.push_back("--compare-group");
        args.push_back(compareGroup);
    }
    return args;
}

std::vector<std::string_view> toViews(const std::vector<std::string>& owned) {
    std::vector<std::string_view> views;
    views.reserve(owned.size());
    for (const std::string& value : owned) {
        views.push_back(value);
    }
    return views;
}

}  // namespace test_support
