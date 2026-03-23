#include "path_tracer/cli/command_context.h"
#include "path_tracer/cli/render_command.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();

    const auto serialOwned = test_support::renderArgs("cornell-box",
                                                      "cornell_mt_serial_regression",
                                                      32,
                                                      32,
                                                      1,
                                                      2,
                                                      17,
                                                      "full-mis",
                                                      "path",
                                                      1);
    const auto autoOwned = test_support::renderArgs("cornell-box",
                                                    "cornell_mt_auto_regression",
                                                    32,
                                                    32,
                                                    1,
                                                    2,
                                                    17,
                                                    "full-mis");

    TEST_CHECK(pt::runRenderCommand(context, test_support::toViews(serialOwned)) == 0);
    TEST_CHECK(pt::runRenderCommand(context, test_support::toViews(autoOwned)) == 0);

    const std::filesystem::path serialRun = context.outputRoot / "runs" / "cornell_mt_serial_regression" / "run.json";
    const std::filesystem::path autoRun = context.outputRoot / "runs" / "cornell_mt_auto_regression" / "run.json";
    TEST_CHECK(std::filesystem::exists(serialRun));
    TEST_CHECK(std::filesystem::exists(autoRun));
    TEST_CHECK(test_support::extractJsonString(serialRun, "thread_configuration") == "fixed-1-effective-1");
    TEST_CHECK(test_support::extractJsonString(autoRun, "thread_configuration").find("auto-effective-") == 0);
    TEST_CHECK(test_support::containsText(serialRun, "\"status\": \"succeeded\""));
    TEST_CHECK(test_support::containsText(autoRun, "\"status\": \"succeeded\""));
    return 0;
}
