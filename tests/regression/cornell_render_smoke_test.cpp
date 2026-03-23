#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../test_support.h"

#include <algorithm>
#include <filesystem>
#include <string_view>
#include <vector>

int main() {
    pt::CommandContext context = pt::CommandContext::createDefault();
    const std::filesystem::path runDir = context.outputRoot / "runs" / "cornell_smoke";
    std::filesystem::remove_all(runDir);

    const std::vector<std::string_view> args {
        "--scene", "cornell-box",
        "--output-name", "cornell_smoke",
        "--width", "32",
        "--height", "32",
        "--spp", "1",
        "--max-depth", "2",
        "--seed", "7",
        "--preview",
        "--direct-light-mode", "full-mis",
    };

    const int exitCode = pt::runRenderCommand(context, args);
    TEST_CHECK(exitCode == 0);
    TEST_CHECK(std::filesystem::exists(runDir / "final.exr"));
    TEST_CHECK(std::filesystem::exists(runDir / "preview.png"));
    TEST_CHECK(std::filesystem::exists(runDir / "run.json"));
    TEST_CHECK(test_support::containsText(runDir / "run.json", "\"direct_light_mode\": \"full-mis\""));
    TEST_CHECK(test_support::containsText(runDir / "run.json", "\"strategy_summary\":"));

    int width = 0;
    int height = 0;
    const auto luminance = test_support::readPngLuminance(runDir / "preview.png", width, height);
    TEST_CHECK(width == 32);
    TEST_CHECK(height == 32);
    TEST_CHECK(std::count_if(luminance.begin(), luminance.end(), [](double value) { return value > 1.0e-3; }) > 512);
    return 0;
}
