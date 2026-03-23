#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace test_support {

std::filesystem::path repoRoot();
std::filesystem::path sceneRoot(const std::string& sceneId);
std::filesystem::path sceneXml(const std::string& sceneId);
std::filesystem::path sceneObj(const std::string& sceneId);
std::filesystem::path sceneMtl(const std::string& sceneId);
std::filesystem::path runDir(const std::string& outputName);
std::filesystem::path runManifest(const std::string& outputName);
std::vector<std::string> renderArgs(const std::string& sceneId,
                                    const std::string& outputName,
                                    int width,
                                    int height,
                                    int samplesPerPixel,
                                    int maxDepth,
                                    int seed,
                                    const std::string& directLightMode,
                                    const std::string& integratorMode = "path",
                                    std::optional<int> threads = std::nullopt,
                                    bool preview = true,
                                    const std::string& compareGroup = "");
std::vector<std::string_view> toViews(const std::vector<std::string>& owned);

}  // namespace test_support
