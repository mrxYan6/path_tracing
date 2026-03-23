#pragma once

#include <filesystem>
#include <string>

namespace pt {

struct CommandContext {
    std::filesystem::path repoRoot;
    std::filesystem::path outputRoot;
    std::filesystem::path tempRoot;
    std::string hardwareLabel;

    static CommandContext createDefault();
};

}  // namespace pt
