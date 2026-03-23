#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

namespace {

std::vector<double> renderAndReadPreview(const pt::CommandContext& context,
                                         const std::string& sceneId,
                                         const std::string& outputName,
                                         int width,
                                         int height,
                                         int spp,
                                         int maxDepth,
                                         int seed,
                                         const std::string& directLightMode) {
    const std::vector<std::string> ownedArgs = test_support::renderArgs(sceneId,
                                                                        outputName,
                                                                        width,
                                                                        height,
                                                                        spp,
                                                                        maxDepth,
                                                                        seed,
                                                                        directLightMode);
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

    const auto livingArea = renderAndReadPreview(context, "living-room", "living_mis_area_probe", 64, 36, 2, 4, 7, "area-mis");
    const auto livingFull = renderAndReadPreview(context, "living-room", "living_mis_full_probe", 64, 36, 2, 4, 7, "full-mis");
    const auto livingReference = renderAndReadPreview(context, "living-room", "living_mis_reference_probe", 64, 36, 8, 4, 7, "full-mis");

    const double livingAreaMae = test_support::meanAbsoluteDifference(livingArea, livingReference);
    const double livingFullMae = test_support::meanAbsoluteDifference(livingFull, livingReference);
    TEST_CHECK(livingFullMae <= livingAreaMae * 0.90);
    TEST_CHECK(test_support::brightOutlierRatio(livingFull) <= test_support::brightOutlierRatio(livingArea) * 1.10 + 1.0e-4);

    const auto veachArea = renderAndReadPreview(context, "veach-mis", "veach_mis_area_probe", 64, 64, 4, 4, 5, "area-mis");
    const auto veachFull = renderAndReadPreview(context, "veach-mis", "veach_mis_full_probe", 64, 64, 4, 4, 5, "full-mis");
    const auto veachReference = renderAndReadPreview(context, "veach-mis", "veach_mis_reference_probe", 64, 64, 16, 4, 5, "full-mis");

    const double veachAreaMae = test_support::meanAbsoluteDifference(veachArea, veachReference);
    const double veachFullMae = test_support::meanAbsoluteDifference(veachFull, veachReference);
    TEST_CHECK(veachFullMae <= veachAreaMae * 1.02);
    TEST_CHECK(test_support::litPixelRatio(veachFull) >= test_support::litPixelRatio(veachArea) * 0.95);
    TEST_CHECK(test_support::brightOutlierRatio(veachFull) <= test_support::brightOutlierRatio(veachArea) * 1.05 + 1.0e-4);
    return 0;
}
