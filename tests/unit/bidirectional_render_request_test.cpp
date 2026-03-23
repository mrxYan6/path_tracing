#include "path_tracer/core/render_request.h"

#include "../test_support.h"

int main() {
    pt::RenderRequest validPath;
    validPath.sceneId = "cornell-box";
    validPath.outputName = "valid_path_case";
    validPath.integratorMode = pt::IntegratorMode::Path;
    validPath.directLightMode = pt::DirectLightMode::FullMis;
    validPath.directLightModeExplicit = true;
    TEST_CHECK(validPath.validate().empty());

    pt::RenderRequest invalidBdpt = validPath;
    invalidBdpt.outputName = "invalid_bdpt_case";
    invalidBdpt.integratorMode = pt::IntegratorMode::Bdpt;
    const auto errors = invalidBdpt.validate();
    TEST_CHECK(!errors.empty());
    TEST_CHECK(errors.front().find("direct light mode cannot be explicitly set when integrator is bdpt") != std::string::npos);

    pt::RenderRequest validBdpt = validPath;
    validBdpt.outputName = "valid_bdpt_case";
    validBdpt.integratorMode = pt::IntegratorMode::Bdpt;
    validBdpt.directLightModeExplicit = false;
    TEST_CHECK(validBdpt.validate().empty());
    return 0;
}
