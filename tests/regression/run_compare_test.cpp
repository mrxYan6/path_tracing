#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/compare_command.h"
#include "path_tracer/cli/render_command.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

#include <filesystem>
#include <string_view>
#include <vector>

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();

    const std::vector<std::string_view> baselineArgs {
        "--scene", "cornell-box",
        "--output-name", "cornell_budget_baseline",
        "--width", "24",
        "--height", "24",
        "--spp", "4",
        "--max-depth", "4",
        "--seed", "11",
        "--threads", "1",
        "--preview",
        "--compare-group", "cornell-mis-compare",
        "--direct-light-mode", "area-mis",
    };
    const std::vector<std::string_view> upgradeArgs {
        "--scene", "cornell-box",
        "--output-name", "cornell_budget_upgrade",
        "--width", "24",
        "--height", "24",
        "--spp", "4",
        "--max-depth", "4",
        "--seed", "11",
        "--preview",
        "--compare-group", "cornell-mis-compare",
        "--direct-light-mode", "full-mis",
    };
    const std::vector<std::string_view> referenceArgs {
        "--scene", "cornell-box",
        "--output-name", "cornell_budget_reference",
        "--width", "24",
        "--height", "24",
        "--spp", "16",
        "--max-depth", "4",
        "--seed", "11",
        "--preview",
        "--compare-group", "cornell-mis-compare",
        "--direct-light-mode", "full-mis",
    };

    TEST_CHECK(pt::runRenderCommand(context, baselineArgs) == 0);
    TEST_CHECK(pt::runRenderCommand(context, upgradeArgs) == 0);
    TEST_CHECK(pt::runRenderCommand(context, referenceArgs) == 0);

    const std::vector<std::string_view> compareArgs {
        "--left", "output/runs/cornell_budget_baseline/run.json",
        "--right", "output/runs/cornell_budget_upgrade/run.json",
        "--reference", "output/runs/cornell_budget_reference/run.json",
    };
    TEST_CHECK(pt::runCompareCommand(context, compareArgs) == 0);

    const std::filesystem::path comparePath = context.outputRoot / "comparisons"
        / "cornell_budget_baseline__vs__cornell_budget_upgrade.json";
    TEST_CHECK(std::filesystem::exists(comparePath));
    TEST_CHECK(test_support::containsText(comparePath, "\"budget_match\": true"));
    TEST_CHECK(test_support::containsText(comparePath, "\"left_integrator_mode\": \"path\""));
    TEST_CHECK(test_support::containsText(comparePath, "\"right_integrator_mode\": \"path\""));
    TEST_CHECK(test_support::containsText(comparePath, "\"reference_run_id\": \"cornell_budget_reference\""));
    TEST_CHECK(test_support::containsText(comparePath, "\"left_direct_light_mode\": \"area-mis\""));
    TEST_CHECK(test_support::containsText(comparePath, "\"right_direct_light_mode\": \"full-mis\""));
    TEST_CHECK(test_support::containsText(comparePath, "\"left_strategy_summary\":"));
    TEST_CHECK(test_support::extractJsonString(context.outputRoot / "runs" / "cornell_budget_baseline" / "run.json",
                                               "thread_configuration")
        == "fixed-1-effective-1");
    TEST_CHECK(test_support::extractJsonString(context.outputRoot / "runs" / "cornell_budget_upgrade" / "run.json",
                                               "thread_configuration")
        .find("auto-effective-") == 0);

    const std::vector<std::string_view> invalidCompareArgs {
        "--left", "output/runs/cornell_budget_upgrade/run.json",
        "--right", "output/runs/cornell_budget_baseline/run.json",
    };
    TEST_CHECK(pt::runCompareCommand(context, invalidCompareArgs) == 2);
    return 0;
}
