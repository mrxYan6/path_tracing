#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/scene/scene_validator.h"

#include "../test_support.h"

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();

    pt::RenderRequest cornellRequest;
    cornellRequest.sceneId = "cornell-box";
    const pt::Scene cornellScene = pt::buildScene(pt::validateSceneRequest(context, cornellRequest));
    TEST_CHECK(cornellScene.emitterStrategy.availability == pt::StrategyAvailability::Enabled);
    TEST_CHECK(cornellScene.environmentStrategy.availability == pt::StrategyAvailability::Disabled);
    TEST_CHECK(cornellScene.emissiveHitStrategy.availability == pt::StrategyAvailability::Enabled);

    pt::RenderRequest veachRequest;
    veachRequest.sceneId = "veach-mis";
    const pt::Scene veachScene = pt::buildScene(pt::validateSceneRequest(context, veachRequest));
    TEST_CHECK(veachScene.emitterStrategy.availability == pt::StrategyAvailability::Enabled);
    TEST_CHECK(veachScene.environmentStrategy.availability == pt::StrategyAvailability::Disabled);
    TEST_CHECK(veachScene.strategySummary().find("area_emitter=enabled") != std::string::npos);

    pt::RenderRequest livingRequest;
    livingRequest.sceneId = "living-room";
    const pt::Scene livingScene = pt::buildScene(pt::validateSceneRequest(context, livingRequest));
    TEST_CHECK(livingScene.emitterStrategy.availability == pt::StrategyAvailability::Fallback);
    TEST_CHECK(livingScene.environmentStrategy.availability == pt::StrategyAvailability::Enabled);
    TEST_CHECK(livingScene.emissiveHitStrategy.availability == pt::StrategyAvailability::Fallback);
    TEST_CHECK(livingScene.strategySummary().find("environment=enabled") != std::string::npos);
    return 0;
}
