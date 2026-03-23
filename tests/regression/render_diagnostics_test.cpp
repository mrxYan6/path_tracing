#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../test_support.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <iterator>
#include <string_view>
#include <vector>

int main() {
    pt::CommandContext context = pt::CommandContext::createDefault();
    const std::vector<std::string_view> args {
        "--scene", "living-room",
        "--output-name", "cornell_diagnostics_case",
        "--width", "32",
        "--height", "18",
        "--spp", "1",
        "--max-depth", "2",
        "--seed", "13",
        "--preview",
        "--direct-light-mode", "full-mis",
    };

    TEST_CHECK(pt::runRenderCommand(context, args) == 0);
    std::ifstream in(context.outputRoot / "runs" / "cornell_diagnostics_case" / "debug.log");
    const std::string log((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    TEST_CHECK(log.find("loaded scene") != std::string::npos);
    TEST_CHECK(log.find("direct_light_mode=full-mis") != std::string::npos);
    TEST_CHECK(log.find("thread_configuration=") != std::string::npos);
    TEST_CHECK(log.find("eligible_emitters=") != std::string::npos);
    TEST_CHECK(log.find("strategy_summary=") != std::string::npos);
    TEST_CHECK(log.find("completed render") != std::string::npos);

    std::istringstream lines(log);
    std::string line;
    int lastPercent = -1;
    while (std::getline(lines, line)) {
        const auto percentStart = line.find('(');
        const auto percentEnd = line.find("%)");
        if (percentStart == std::string::npos || percentEnd == std::string::npos || percentEnd <= percentStart + 1) {
            continue;
        }
        const int percent = std::stoi(line.substr(percentStart + 1, percentEnd - percentStart - 1));
        TEST_CHECK(percent >= lastPercent);
        lastPercent = percent;
    }
    return 0;
}
