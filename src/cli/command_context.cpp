#include "path_tracer/cli/command_context.h"

#include <filesystem>
#include <stdexcept>

namespace pt {

CommandContext CommandContext::createDefault() {
    std::filesystem::path current = std::filesystem::current_path();
    while (!current.empty()) {
        if (std::filesystem::exists(current / ".specify") && std::filesystem::exists(current / "specs")) {
            return CommandContext {
                current,
                current / "output",
                current / "tmp",
                "local-cpu",
            };
        }
        current = current.parent_path();
    }
    throw std::runtime_error("unable to determine repository root");
}

}  // namespace pt
