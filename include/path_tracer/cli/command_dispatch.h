#pragma once

#include <string>
#include <vector>

namespace pt {

struct CommandContext;

int dispatchCommand(const CommandContext& context, const std::vector<std::string>& args);

}  // namespace pt
