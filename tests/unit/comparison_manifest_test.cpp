#include "path_tracer/core/comparison_manifest.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

int main() {
    const std::filesystem::path outputPath = test_support::repoRoot() / "tmp" / "comparison_manifest_test.json";

    pt::ComparisonManifest manifest;
    manifest.leftRunId = "baseline";
    manifest.rightRunId = "upgrade";
    manifest.sceneId = "veach-mis";
    manifest.width = 64;
    manifest.height = 64;
    manifest.leftSamplesPerPixel = 4;
    manifest.rightSamplesPerPixel = 4;
    manifest.leftMaxDepth = 4;
    manifest.rightMaxDepth = 4;
    manifest.seed = 42U;
    manifest.budgetMatch = true;
    manifest.leftDirectLightMode = "area-mis";
    manifest.rightDirectLightMode = "full-mis";
    manifest.leftStrategySummary = "area_emitter=enabled environment=disabled emissive_hit=enabled";
    manifest.rightStrategySummary = "area_emitter=enabled environment=enabled emissive_hit=enabled";
    manifest.leftElapsedSeconds = 1.25;
    manifest.rightElapsedSeconds = 1.30;
    manifest.runtimeDeltaSeconds = 0.05;
    manifest.qualityDeltaSummary = "improved";
    manifest.structuredArtifactCheck = "pass";
    manifest.result = "pass";
    manifest.leftManifestPath = "output/runs/baseline/run.json";
    manifest.rightManifestPath = "output/runs/upgrade/run.json";
    manifest.leftPreviewPath = "output/runs/baseline/preview.png";
    manifest.rightPreviewPath = "output/runs/upgrade/preview.png";
    manifest.referenceManifestPath = "output/runs/reference/run.json";
    manifest.referenceRunId = "reference";

    pt::writeComparisonManifest(outputPath, manifest);
    TEST_CHECK(test_support::containsText(outputPath, "\"budget_match\": true"));
    TEST_CHECK(test_support::containsText(outputPath, "\"left_direct_light_mode\": \"area-mis\""));
    TEST_CHECK(test_support::containsText(outputPath, "\"right_direct_light_mode\": \"full-mis\""));
    TEST_CHECK(test_support::containsText(outputPath, "\"left_strategy_summary\": \"area_emitter=enabled environment=disabled emissive_hit=enabled\""));
    TEST_CHECK(test_support::containsText(outputPath, "\"reference_run_id\": \"reference\""));
    TEST_CHECK(test_support::containsText(outputPath, "\"result\": \"pass\""));
    return 0;
}
