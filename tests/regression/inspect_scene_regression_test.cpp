#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/inspect_scene_command.h"
#include "path_tracer/cli/render_command.h"

#include "../test_support.h"

#include <filesystem>
#include <iostream>
#include <sstream>
#include <string_view>
#include <vector>

int main() {
    pt::CommandContext context = pt::CommandContext::createDefault();
    const std::vector<std::string_view> inspectArgs {
        "--scene", "living-room",
    };
    std::ostringstream capture;
    auto* oldBuffer = std::cout.rdbuf(capture.rdbuf());
    TEST_CHECK(pt::runInspectSceneCommand(context, inspectArgs) == 0);
    std::cout.rdbuf(oldBuffer);
    TEST_CHECK(capture.str().find("eligible_emitters=") != std::string::npos);
    TEST_CHECK(capture.str().find("strategy_summary=") != std::string::npos);
    TEST_CHECK(capture.str().find("strategy name=environment availability=enabled") != std::string::npos);
    TEST_CHECK(capture.str().find("rejected material=") != std::string::npos);

    const std::vector<std::string_view> renderArgs {
        "--scene", "missing-scene",
        "--output-name", "missing_scene_case",
        "--width", "16",
        "--height", "16",
        "--spp", "1",
        "--max-depth", "2",
    };
    TEST_CHECK(pt::runRenderCommand(context, renderArgs) == 2);
    TEST_CHECK(std::filesystem::exists(context.outputRoot / "runs" / "missing_scene_case" / "run.json"));
    return 0;
}
