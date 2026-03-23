#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_options.h"

#include "../test_support.h"

#include <string_view>
#include <vector>

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    const std::vector<std::string_view> args {
        "--scene", "cornell-box",
        "--output-name", "options_case",
        "--width", "64",
        "--height", "48",
        "--spp", "8",
        "--max-depth", "6",
        "--integrator", "bdpt",
        "--threads", "3",
        "--seed", "99",
        "--compare-group", "cornell-quality",
        "--benchmark-role", "reference",
        "--reference-run-id", "cornell_reference",
        "--direct-light-mode", "full-mis",
        "--preview",
    };

    const pt::RenderRequest request = pt::parseRenderOptions(context, args);
    TEST_CHECK(request.sceneId == "cornell-box");
    TEST_CHECK(request.outputName == "options_case");
    TEST_CHECK(request.width == 64);
    TEST_CHECK(request.height == 48);
    TEST_CHECK(request.samplesPerPixel == 8);
    TEST_CHECK(request.maxDepth == 6);
    TEST_CHECK(request.integratorMode == pt::IntegratorMode::Bdpt);
    TEST_CHECK(request.requestedThreads.has_value() && request.requestedThreads.value() == 3);
    TEST_CHECK(request.seed.has_value() && request.seed.value() == 99U);
    TEST_CHECK(request.previewEnabled);
    TEST_CHECK(request.compareGroup == "cornell-quality");
    TEST_CHECK(request.benchmarkRole == "reference");
    TEST_CHECK(request.referenceRunId == "cornell_reference");
    TEST_CHECK(request.directLightMode == pt::DirectLightMode::FullMis);
    TEST_CHECK(request.directLightModeExplicit);
    TEST_CHECK(pt::pathResidesWithin(context.outputRoot, request.outputDir));
    TEST_CHECK(pt::pathResidesWithin(context.tempRoot, request.tempDir));
    return 0;
}
