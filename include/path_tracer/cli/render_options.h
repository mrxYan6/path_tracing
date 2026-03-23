#pragma once

#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/render_request.h"

#include <string_view>
#include <vector>

namespace pt {

RenderRequest parseRenderOptions(const CommandContext& context, const std::vector<std::string_view>& args);

}  // namespace pt
