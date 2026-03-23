#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include <iostream>
#include <string_view>
#include <vector>

int main() {
    pt::CommandContext context = pt::CommandContext::createDefault();
    const std::vector<std::string_view> args {
        "--scene", "cornell-box",
        "--output-name", "cornell-box__512x512__64spp",
        "--width", "512",
        "--height", "512",
        "--spp", "64",
        "--max-depth", "8",
        "--seed", "42",
        "--preview",
    };
    const int exitCode = pt::runRenderCommand(context, args);
    if (exitCode != 0) {
        std::cerr << "benchmark render failed with exit code " << exitCode << '\n';
    }
    return exitCode;
}
