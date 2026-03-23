#include "path_tracer/cli/inspect_scene_command.h"

#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/scene/scene_validator.h"

#include <iostream>
#include <iterator>

namespace pt {

int runInspectSceneCommand(const CommandContext& context, const std::vector<std::string_view>& args) {
    RenderRequest request;
    for (int i = 0; i < std::ssize(args); ++i) {
        const std::string_view key = args[i];
        if (key == "--scene" && i + 1 < std::ssize(args)) {
            request.sceneId = std::string(args[++i]);
        } else {
            std::cerr << "invalid inspect-scene argument: " << key << '\n';
            return 1;
        }
    }
    if (request.sceneId.empty()) {
        std::cerr << "--scene is required\n";
        return 1;
    }

    try {
        const SceneValidationReport report = validateSceneRequest(context, request);
        const Scene scene = buildScene(report);
        std::cout << "scene=" << report.sceneId
                  << " triangles=" << report.geometry.triangles.size()
                  << " materials=" << report.geometry.materials.size()
                  << " lights=" << report.description.lights.size()
                  << " warnings=" << report.warnings.size()
                  << " eligible_emitters=" << scene.activeEmitterCount()
                  << " rejected_emitters=" << scene.rejectedEmitters.size()
                  << " strategy_summary=\"" << scene.strategySummary() << "\"\n";
        std::cout << "strategy name=" << scene.emitterStrategy.name
                  << " availability=" << toString(scene.emitterStrategy.availability)
                  << " reason=" << scene.emitterStrategy.diagnosticReason << '\n';
        std::cout << "strategy name=" << scene.environmentStrategy.name
                  << " availability=" << toString(scene.environmentStrategy.availability)
                  << " reason=" << scene.environmentStrategy.diagnosticReason << '\n';
        std::cout << "strategy name=" << scene.emissiveHitStrategy.name
                  << " availability=" << toString(scene.emissiveHitStrategy.availability)
                  << " reason=" << scene.emissiveHitStrategy.diagnosticReason << '\n';
        for (const RejectedEmitter& emitter : scene.rejectedEmitters) {
            std::cout << "rejected material=" << emitter.materialName
                      << " kind=" << toString(emitter.eligibility)
                      << " reason=" << emitter.reason << '\n';
        }
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 2;
    }
}

}  // namespace pt
