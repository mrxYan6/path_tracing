#include "path_tracer/cli/render_command.h"

#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_options.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/core/run_controller.h"

#include <iostream>

namespace pt {

int runRenderCommand(const CommandContext& context, const std::vector<std::string_view>& args) {
    RenderRequest request;
    try {
        request = parseRenderOptions(context, args);
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }

    if (request.benchmarkRole.empty() && !request.compareGroup.empty()) {
        request.benchmarkRole = request.integratorMode == IntegratorMode::Bdpt
            ? "upgrade"
            : (request.directLightMode == DirectLightMode::FullMis ? "upgrade" : "baseline");
    }

    auto validationErrors = request.validate();
    if (!validationErrors.empty()) {
        std::cerr << validationErrors.front() << '\n';
        return 1;
    }
    RunController controller;
    return controller.execute(context, request);
}

}  // namespace pt
