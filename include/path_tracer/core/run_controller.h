#pragma once

#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/render_request.h"

namespace pt {

class RunController {
public:
    int execute(const CommandContext& context, RenderRequest request) const;
};

}  // namespace pt
