#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/compare_command.h"
#include "path_tracer/cli/render_command.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

#include <filesystem>
#include <vector>

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();

    const std::vector<std::string> pathArgsOwned = test_support::renderArgs("cornell-box",
                                                                            "cornell_mode_path",
                                                                            24,
                                                                            24,
                                                                            4,
                                                                            4,
                                                                            23,
                                                                            "full-mis",
                                                                            "path");
    const std::vector<std::string> bdptArgsOwned = test_support::renderArgs("cornell-box",
                                                                            "cornell_mode_bdpt",
                                                                            24,
                                                                            24,
                                                                            4,
                                                                            4,
                                                                            23,
                                                                            "area-mis",
                                                                            "bdpt");
    const std::vector<std::string> livingArgsOwned = test_support::renderArgs("living-room",
                                                                              "living_mode_bdpt",
                                                                              32,
                                                                              18,
                                                                              1,
                                                                              4,
                                                                              7,
                                                                              "area-mis",
                                                                              "bdpt");
    TEST_CHECK(pt::runRenderCommand(context, test_support::toViews(pathArgsOwned)) == 0);
    TEST_CHECK(pt::runRenderCommand(context, test_support::toViews(bdptArgsOwned)) == 0);
    TEST_CHECK(pt::runRenderCommand(context, test_support::toViews(livingArgsOwned)) == 0);

    const std::vector<std::string_view> compareArgs {
        "--left", "output/runs/cornell_mode_path/run.json",
        "--right", "output/runs/cornell_mode_bdpt/run.json",
    };
    TEST_CHECK(pt::runCompareCommand(context, compareArgs) == 0);

    const std::filesystem::path comparePath = context.outputRoot / "comparisons"
        / "cornell_mode_path__vs__cornell_mode_bdpt.json";
    TEST_CHECK(std::filesystem::exists(comparePath));
    TEST_CHECK(test_support::containsText(comparePath, "\"left_integrator_mode\": \"path\""));
    TEST_CHECK(test_support::containsText(comparePath, "\"right_integrator_mode\": \"bdpt\""));
    TEST_CHECK(test_support::extractJsonString(test_support::runManifest("cornell_mode_path"), "integrator_mode") == "path");
    TEST_CHECK(test_support::extractJsonString(test_support::runManifest("cornell_mode_bdpt"), "integrator_mode") == "bdpt");
    TEST_CHECK(test_support::extractJsonString(test_support::runManifest("living_mode_bdpt"), "support_level")
        == "camera_only_environment");
    return 0;
}
