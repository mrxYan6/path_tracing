#pragma once

#include <string_view>
#include <vector>

namespace pt {

struct CommandContext;

int runCompareCommand(const CommandContext& context, const std::vector<std::string_view>& args);

}  // namespace pt
