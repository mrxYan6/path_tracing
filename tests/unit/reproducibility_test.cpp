#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../test_support.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

namespace {

std::vector<char> readBytes(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<char>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

}  // namespace

int main() {
    pt::CommandContext context = pt::CommandContext::createDefault();
    const std::string corridorScene = (context.repoRoot / "tests" / "fixtures" / "scenes" / "bdpt-corridor" / "scene.xml").string();
    const std::vector<std::string_view> argsSerial {
        "--scene", "cornell-box",
        "--output-name", "cornell_seed42_serial",
        "--width", "24",
        "--height", "24",
        "--spp", "4",
        "--max-depth", "4",
        "--seed", "42",
        "--threads", "1",
        "--preview",
    };
    const std::vector<std::string_view> argsAutoA {
        "--scene", "cornell-box",
        "--output-name", "cornell_seed42_auto_a",
        "--width", "24",
        "--height", "24",
        "--spp", "4",
        "--max-depth", "4",
        "--seed", "42",
        "--preview",
    };
    const std::vector<std::string_view> argsAutoB {
        "--scene", "cornell-box",
        "--output-name", "cornell_seed42_auto_b",
        "--width", "24",
        "--height", "24",
        "--spp", "4",
        "--max-depth", "4",
        "--seed", "42",
        "--preview",
    };

    TEST_CHECK(pt::runRenderCommand(context, argsSerial) == 0);
    TEST_CHECK(pt::runRenderCommand(context, argsAutoA) == 0);
    TEST_CHECK(pt::runRenderCommand(context, argsAutoB) == 0);

    const auto serialExr = readBytes(context.outputRoot / "runs" / "cornell_seed42_serial" / "final.exr");
    const auto autoAExr = readBytes(context.outputRoot / "runs" / "cornell_seed42_auto_a" / "final.exr");
    const auto autoBExr = readBytes(context.outputRoot / "runs" / "cornell_seed42_auto_b" / "final.exr");
    TEST_CHECK(serialExr == autoAExr);
    TEST_CHECK(autoAExr == autoBExr);

    const std::vector<std::string_view> bdptArgsA {
        "--scene", corridorScene,
        "--output-name", "corridor_seed42_bdpt_a",
        "--width", "24",
        "--height", "24",
        "--spp", "2",
        "--max-depth", "6",
        "--seed", "42",
        "--integrator", "bdpt",
        "--preview",
    };
    const std::vector<std::string_view> bdptArgsB {
        "--scene", corridorScene,
        "--output-name", "corridor_seed42_bdpt_b",
        "--width", "24",
        "--height", "24",
        "--spp", "2",
        "--max-depth", "6",
        "--seed", "42",
        "--integrator", "bdpt",
        "--preview",
    };

    TEST_CHECK(pt::runRenderCommand(context, bdptArgsA) == 0);
    TEST_CHECK(pt::runRenderCommand(context, bdptArgsB) == 0);
    const auto bdptAExr = readBytes(context.outputRoot / "runs" / "corridor_seed42_bdpt_a" / "final.exr");
    const auto bdptBExr = readBytes(context.outputRoot / "runs" / "corridor_seed42_bdpt_b" / "final.exr");
    TEST_CHECK(bdptAExr == bdptBExr);
    return 0;
}
