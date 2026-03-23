#include "path_tracer/core/render_execution.h"

#include "../test_support.h"

int main() {
    pt::RenderRequest autoRequest;
    autoRequest.sceneId = "cornell-box";
    autoRequest.outputName = "render_execution_auto";
    autoRequest.width = 32;
    autoRequest.height = 2;
    autoRequest.samplesPerPixel = 1;
    autoRequest.maxDepth = 1;

    const pt::RenderExecutionPlan autoPlan = pt::resolveRenderExecution(autoRequest);
    TEST_CHECK(autoPlan.autoSelected);
    TEST_CHECK(autoPlan.availableHardwareThreads >= 1);
    TEST_CHECK(autoPlan.effectiveThreads >= 1);
    TEST_CHECK(autoPlan.effectiveThreads <= autoRequest.height);
    TEST_CHECK(autoPlan.totalRows == autoRequest.height);
    TEST_CHECK(autoPlan.threadConfigurationLabel.find("auto-effective-") == 0);

    pt::RenderRequest serialRequest = autoRequest;
    serialRequest.requestedThreads = 1;
    const pt::RenderExecutionPlan serialPlan = pt::resolveRenderExecution(serialRequest);
    TEST_CHECK(!serialPlan.autoSelected);
    TEST_CHECK(serialPlan.effectiveThreads == 1);
    TEST_CHECK(serialPlan.threadConfigurationLabel == "fixed-1-effective-1");

    pt::RenderRequest clampedRequest = autoRequest;
    clampedRequest.height = 3;
    clampedRequest.requestedThreads = 999;
    const pt::RenderExecutionPlan clampedPlan = pt::resolveRenderExecution(clampedRequest);
    TEST_CHECK(!clampedPlan.autoSelected);
    TEST_CHECK(clampedPlan.effectiveThreads >= 1);
    TEST_CHECK(clampedPlan.effectiveThreads <= clampedRequest.height);
    TEST_CHECK(clampedPlan.effectiveThreads <= clampedPlan.availableHardwareThreads);
    TEST_CHECK(clampedPlan.threadConfigurationLabel.find("fixed-999-effective-") == 0);
    return 0;
}
