#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../test_support.h"

#include <algorithm>
#include <string_view>
#include <vector>

namespace {

double litPixelRatio(const std::vector<double>& luminance) {
    const auto litPixels = std::count_if(luminance.begin(), luminance.end(), [](double value) {
        return value >= 0.05;
    });
    return luminance.empty() ? 0.0 : double(litPixels) / double(luminance.size());
}

double brightOutlierRatio(const std::vector<double>& luminance) {
    const auto brightPixels = std::count_if(luminance.begin(), luminance.end(), [](double value) {
        return value >= 0.98;
    });
    return luminance.empty() ? 0.0 : double(brightPixels) / double(luminance.size());
}

}  // namespace

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();

    const std::vector<std::string_view> veachBaselineArgs {
        "--scene", "veach-mis",
        "--output-name", "veach_quality_baseline",
        "--width", "64",
        "--height", "64",
        "--spp", "4",
        "--max-depth", "4",
        "--seed", "5",
        "--preview",
        "--direct-light-mode", "bsdf-only",
    };
    const std::vector<std::string_view> veachUpgradeArgs {
        "--scene", "veach-mis",
        "--output-name", "veach_quality_upgrade",
        "--width", "64",
        "--height", "64",
        "--spp", "4",
        "--max-depth", "4",
        "--seed", "5",
        "--preview",
        "--direct-light-mode", "area-mis",
    };
    const std::vector<std::string_view> livingBaselineArgs {
        "--scene", "living-room",
        "--output-name", "living_quality_baseline",
        "--width", "64",
        "--height", "36",
        "--spp", "2",
        "--max-depth", "4",
        "--seed", "7",
        "--preview",
        "--direct-light-mode", "bsdf-only",
    };
    const std::vector<std::string_view> livingUpgradeArgs {
        "--scene", "living-room",
        "--output-name", "living_quality_upgrade",
        "--width", "64",
        "--height", "36",
        "--spp", "2",
        "--max-depth", "4",
        "--seed", "7",
        "--preview",
        "--direct-light-mode", "area-mis",
    };

    TEST_CHECK(pt::runRenderCommand(context, veachBaselineArgs) == 0);
    TEST_CHECK(pt::runRenderCommand(context, veachUpgradeArgs) == 0);
    TEST_CHECK(pt::runRenderCommand(context, livingBaselineArgs) == 0);
    TEST_CHECK(pt::runRenderCommand(context, livingUpgradeArgs) == 0);

    int width = 0;
    int height = 0;
    const auto veachBaseline = test_support::readPngLuminance(
        context.outputRoot / "runs" / "veach_quality_baseline" / "preview.png", width, height);
    int upgradeWidth = 0;
    int upgradeHeight = 0;
    const auto veachUpgrade = test_support::readPngLuminance(
        context.outputRoot / "runs" / "veach_quality_upgrade" / "preview.png", upgradeWidth, upgradeHeight);
    TEST_CHECK(width == upgradeWidth && height == upgradeHeight);
    TEST_CHECK(litPixelRatio(veachUpgrade) >= litPixelRatio(veachBaseline) * 1.05);
    TEST_CHECK(brightOutlierRatio(veachUpgrade) <= brightOutlierRatio(veachBaseline) * 1.10 + 1.0e-4);

    int livingWidth = 0;
    int livingHeight = 0;
    const auto livingBaseline = test_support::readPngLuminance(
        context.outputRoot / "runs" / "living_quality_baseline" / "preview.png", livingWidth, livingHeight);
    int livingUpgradeWidth = 0;
    int livingUpgradeHeight = 0;
    const auto livingUpgrade = test_support::readPngLuminance(
        context.outputRoot / "runs" / "living_quality_upgrade" / "preview.png", livingUpgradeWidth, livingUpgradeHeight);
    TEST_CHECK(livingWidth == livingUpgradeWidth && livingHeight == livingUpgradeHeight);
    TEST_CHECK(litPixelRatio(livingUpgrade) >= litPixelRatio(livingBaseline) * 1.05);
    TEST_CHECK(brightOutlierRatio(livingUpgrade) <= brightOutlierRatio(livingBaseline) * 1.10 + 1.0e-4);
    return 0;
}
