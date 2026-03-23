#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/scene/scene_validator.h"

#include "../test_support.h"

#include <algorithm>

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();

    pt::RenderRequest cornellRequest;
    cornellRequest.sceneId = "cornell-box";
    const pt::Scene cornellScene = pt::buildScene(pt::validateSceneRequest(context, cornellRequest));
    TEST_CHECK(cornellScene.activeEmitterCount() == 1);
    TEST_CHECK(cornellScene.rejectedEmitters.empty());

    pt::RenderRequest livingRequest;
    livingRequest.sceneId = "living-room";
    const pt::Scene livingScene = pt::buildScene(pt::validateSceneRequest(context, livingRequest));
    TEST_CHECK(livingScene.hasEnvironmentLight);
    TEST_CHECK(std::any_of(livingScene.rejectedEmitters.begin(),
                           livingScene.rejectedEmitters.end(),
                           [](const pt::RejectedEmitter& emitter) {
                               return emitter.eligibility == pt::EmitterEligibility::RejectedProxy;
                           }));
    return 0;
}
