#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

#include <string>
#include <vector>

namespace {

std::vector<double> renderAndReadPreview(const pt::CommandContext& context,
                                         const std::string& sceneToken,
                                         const std::string& outputName,
                                         int width,
                                         int height,
                                         int spp,
                                         int maxDepth,
                                         int seed,
                                         const std::string& directLightMode,
                                         const std::string& integratorMode) {
    const std::vector<std::string> ownedArgs = test_support::renderArgs(sceneToken,
                                                                        outputName,
                                                                        width,
                                                                        height,
                                                                        spp,
                                                                        maxDepth,
                                                                        seed,
                                                                        directLightMode,
                                                                        integratorMode);
    const std::vector<std::string_view> args = test_support::toViews(ownedArgs);
    TEST_CHECK(pt::runRenderCommand(context, args) == 0);

    int actualWidth = 0;
    int actualHeight = 0;
    const auto luminance = test_support::readPngLuminance(test_support::runDir(outputName) / "preview.png",
                                                          actualWidth,
                                                          actualHeight);
    TEST_CHECK(actualWidth == width);
    TEST_CHECK(actualHeight == height);
    return luminance;
}

}  // namespace

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    const std::string corridorScene = (test_support::repoRoot() / "tests" / "fixtures" / "scenes" / "bdpt-corridor" / "scene.xml").string();

    const auto corridorPath = renderAndReadPreview(context, corridorScene, "corridor_quality_path", 64, 64, 4, 6, 42, "full-mis", "path");
    const auto corridorBdpt = renderAndReadPreview(context, corridorScene, "corridor_quality_bdpt", 64, 64, 4, 6, 42, "area-mis", "bdpt");
    const auto corridorReference = renderAndReadPreview(context, corridorScene, "corridor_quality_reference", 64, 64, 32, 6, 42, "area-mis", "bdpt");

    const double corridorPathMae = test_support::meanAbsoluteDifference(corridorPath, corridorReference);
    const double corridorBdptMae = test_support::meanAbsoluteDifference(corridorBdpt, corridorReference);
    TEST_CHECK(corridorBdptMae <= corridorPathMae * 0.8);

    const auto veachPath = renderAndReadPreview(context, "veach-mis", "veach_quality_path", 64, 64, 2, 8, 42, "full-mis", "path");
    const auto veachBdpt = renderAndReadPreview(context, "veach-mis", "veach_quality_bdpt", 64, 64, 2, 8, 42, "area-mis", "bdpt");
    const auto veachReference = renderAndReadPreview(context, "veach-mis", "veach_quality_reference", 64, 64, 16, 8, 42, "area-mis", "bdpt");

    const double veachPathMae = test_support::meanAbsoluteDifference(veachPath, veachReference);
    const double veachBdptMae = test_support::meanAbsoluteDifference(veachBdpt, veachReference);
    TEST_CHECK(veachBdptMae <= veachPathMae * 1.01 + 1.0e-6);
    TEST_CHECK(test_support::extractJsonString(test_support::runManifest("veach_quality_bdpt"), "integrator_mode") == "bdpt");
    return 0;
}
