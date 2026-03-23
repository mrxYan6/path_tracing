#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/scene/scene_validator.h"

#include "../test_support.h"

#include <algorithm>

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();

    pt::RenderRequest veachRequest;
    veachRequest.sceneId = "veach-mis";
    const pt::SceneValidationReport veachReport = pt::validateSceneRequest(context, veachRequest);
    const pt::Scene veachScene = pt::buildScene(veachReport);
    TEST_CHECK(veachScene.activeEmitterCount() > 0);
    TEST_CHECK(veachScene.rejectedEmitters.empty());

    pt::RenderRequest livingRequest;
    livingRequest.sceneId = "living-room";
    const pt::SceneValidationReport livingReport = pt::validateSceneRequest(context, livingRequest);
    const pt::Scene livingScene = pt::buildScene(livingReport);
    TEST_CHECK(livingScene.hasEnvironmentLight);
    TEST_CHECK(std::any_of(livingScene.rejectedEmitters.begin(),
                           livingScene.rejectedEmitters.end(),
                           [](const pt::RejectedEmitter& emitter) {
                               return emitter.eligibility == pt::EmitterEligibility::RejectedProxy;
                           }));
    return 0;
}
