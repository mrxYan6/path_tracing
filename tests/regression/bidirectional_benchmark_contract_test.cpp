#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

#include <filesystem>
#include <vector>

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    const std::string scenePath = (test_support::repoRoot() / "tests" / "fixtures" / "scenes" / "bdpt-corridor" / "scene.xml").string();

    const std::vector<std::string_view> baselineArgs {
        "--scene", scenePath,
        "--output-name", "corridor_benchmark_path",
        "--width", "32",
        "--height", "32",
        "--spp", "2",
        "--max-depth", "6",
        "--seed", "31",
        "--integrator", "path",
        "--direct-light-mode", "full-mis",
        "--compare-group", "bdpt-benchmark-contract",
        "--benchmark-role", "baseline",
        "--preview",
    };
    const std::vector<std::string_view> upgradeArgs {
        "--scene", scenePath,
        "--output-name", "corridor_benchmark_bdpt",
        "--width", "32",
        "--height", "32",
        "--spp", "2",
        "--max-depth", "6",
        "--seed", "31",
        "--integrator", "bdpt",
        "--compare-group", "bdpt-benchmark-contract",
        "--benchmark-role", "upgrade",
        "--preview",
    };

    TEST_CHECK(pt::runRenderCommand(context, baselineArgs) == 0);
    TEST_CHECK(pt::runRenderCommand(context, upgradeArgs) == 0);

    const auto baselineBenchmark = test_support::benchmarkRecord("bdpt-corridor__32x32__2spp__path__full-mis.json");
    const auto upgradeBenchmark = test_support::benchmarkRecord("bdpt-corridor__32x32__2spp__bdpt.json");
    TEST_CHECK(std::filesystem::exists(baselineBenchmark));
    TEST_CHECK(std::filesystem::exists(upgradeBenchmark));
    TEST_CHECK(test_support::extractJsonString(baselineBenchmark, "role") == "baseline");
    TEST_CHECK(test_support::extractJsonString(upgradeBenchmark, "role") == "upgrade");
    TEST_CHECK(test_support::extractJsonString(baselineBenchmark, "integrator_mode") == "path");
    TEST_CHECK(test_support::extractJsonString(upgradeBenchmark, "integrator_mode") == "bdpt");
    TEST_CHECK(test_support::extractJsonString(upgradeBenchmark, "support_level") == "full");
    return 0;
}
