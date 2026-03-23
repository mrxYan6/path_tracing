#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../test_support.h"

#include <fstream>
#include <iterator>
#include <vector>

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    const std::vector<std::string_view> args {
        "--scene", "living-room",
        "--output-name", "living_bdpt_diagnostics",
        "--width", "32",
        "--height", "18",
        "--spp", "1",
        "--max-depth", "4",
        "--seed", "19",
        "--integrator", "bdpt",
        "--preview",
    };

    TEST_CHECK(pt::runRenderCommand(context, args) == 0);

    const auto manifestPath = context.outputRoot / "runs" / "living_bdpt_diagnostics" / "run.json";
    TEST_CHECK(test_support::extractJsonString(manifestPath, "integrator_mode") == "bdpt");
    TEST_CHECK(test_support::extractJsonString(manifestPath, "support_level") == "camera_only_environment");
    TEST_CHECK(test_support::extractJsonString(manifestPath, "connection_strategy_summary")
        .find("environment_escape_compatibility") != std::string::npos);

    std::ifstream in(context.outputRoot / "runs" / "living_bdpt_diagnostics" / "debug.log");
    const std::string log((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    TEST_CHECK(log.find("integrator_mode=bdpt") != std::string::npos);
    TEST_CHECK(log.find("support_level=camera_only_environment") != std::string::npos);
    TEST_CHECK(log.find("connection_strategy_summary=") != std::string::npos);
    TEST_CHECK(log.find("completed render") != std::string::npos);
    return 0;
}
