#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

#include <vector>

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    const std::string scenePath = (test_support::repoRoot() / "tests" / "fixtures" / "scenes" / "bdpt-corridor" / "scene.xml").string();
    const std::vector<std::string_view> args {
        "--scene", scenePath,
        "--output-name", "bdpt_scene_path_case",
        "--width", "32",
        "--height", "32",
        "--spp", "2",
        "--max-depth", "6",
        "--seed", "17",
        "--integrator", "bdpt",
        "--preview",
    };

    TEST_CHECK(pt::runRenderCommand(context, args) == 0);
    const auto manifestPath = context.outputRoot / "runs" / "bdpt_scene_path_case" / "run.json";
    TEST_CHECK(test_support::extractJsonString(manifestPath, "scene_id") == "bdpt-corridor");
    TEST_CHECK(test_support::extractJsonString(manifestPath, "integrator_mode") == "bdpt");
    TEST_CHECK(test_support::extractJsonString(manifestPath, "support_level") == "full");
    return 0;
}
