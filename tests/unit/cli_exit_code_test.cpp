#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/compare_command.h"
#include "path_tracer/cli/inspect_scene_command.h"
#include "path_tracer/cli/render_command.h"

#include "../test_support.h"

#include <string_view>
#include <vector>

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();
    TEST_CHECK(pt::runRenderCommand(context, {"--bad-flag"}) == 1);
    TEST_CHECK(pt::runRenderCommand(context, {"--scene", "cornell-box", "--output-name", "bad_threads", "--threads", "0"}) == 1);
    TEST_CHECK(pt::runRenderCommand(context,
                                    {"--scene", "cornell-box", "--output-name", "bad_bdpt_mode",
                                     "--integrator", "bdpt", "--direct-light-mode", "full-mis"})
        == 1);
    TEST_CHECK(pt::runCompareCommand(context, {"--left", "only-one"}) == 1);
    TEST_CHECK(pt::runInspectSceneCommand(context, {}) == 1);
    return 0;
}
