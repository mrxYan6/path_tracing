#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/scene/scene_validator.h"

#include "../test_support.h"

int main() {
    pt::Scene emptyScene;
    const pt::SamplingStrategyState emptyEmitter = pt::classifyEmitterStrategy(emptyScene);
    const pt::SamplingStrategyState emptyEnvironment = pt::classifyEnvironmentStrategy(emptyScene);
    const pt::SamplingStrategyState emptyEmissiveHit = pt::classifyEmissiveHitStrategy(emptyScene);
    TEST_CHECK(emptyEmitter.availability == pt::StrategyAvailability::Disabled);
    TEST_CHECK(emptyEnvironment.availability == pt::StrategyAvailability::Disabled);
    TEST_CHECK(emptyEmissiveHit.availability == pt::StrategyAvailability::Disabled);
    TEST_CHECK(emptyEmitter.diagnosticReason.find("no active emitters") != std::string::npos);

    const pt::CommandContext context = pt::CommandContext::createDefault();
    pt::RenderRequest request;
    request.sceneId = "living-room";
    const pt::Scene livingScene = pt::buildScene(pt::validateSceneRequest(context, request));
    TEST_CHECK(livingScene.emitterStrategy.availability == pt::StrategyAvailability::Fallback);
    TEST_CHECK(livingScene.emitterStrategy.diagnosticReason.find("falling back to environment sampling") != std::string::npos);
    TEST_CHECK(livingScene.environmentStrategy.enabled());
    return 0;
}
