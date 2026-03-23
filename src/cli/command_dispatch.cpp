#include "path_tracer/cli/command_dispatch.h"

#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/compare_command.h"
#include "path_tracer/cli/inspect_scene_command.h"
#include "path_tracer/cli/render_command.h"

#include <iostream>
#include <iterator>
#include <string_view>

namespace pt {

int dispatchCommand(const CommandContext& context, const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cout << "usage: path_tracer <render|compare|inspect-scene>\n";
        return 1;
    }

    std::vector<std::string_view> commandArgs;
    commandArgs.reserve(args.size() - 1);
    for (int i = 1; i < std::ssize(args); ++i) {
        commandArgs.emplace_back(args[i]);
    }

    if (args[0] == "render") {
        return runRenderCommand(context, commandArgs);
    }
    if (args[0] == "compare") {
        return runCompareCommand(context, commandArgs);
    }
    if (args[0] == "inspect-scene") {
        return runInspectSceneCommand(context, commandArgs);
    }

    std::cerr << "unknown command: " << args[0] << '\n';
    return 1;
}

}  // namespace pt
