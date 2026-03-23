#include "path_tracer/cli/command_dispatch.h"
#include "path_tracer/cli/command_context.h"

#include <exception>
#include <iostream>
#include <vector>

namespace {

std::vector<std::string> collectArgs(int argc, char** argv) {
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }
    return args;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        pt::CommandContext context = pt::CommandContext::createDefault();
        return pt::dispatchCommand(context, collectArgs(argc, argv));
    } catch (const std::exception& ex) {
        std::cerr << "fatal: " << ex.what() << '\n';
        return 1;
    }
}
