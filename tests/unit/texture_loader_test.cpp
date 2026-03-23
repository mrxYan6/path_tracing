#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/io/texture_loader.h"
#include "path_tracer/scene/scene_validator.h"
#include "test_support.h"

#include <filesystem>
#include <fstream>

namespace {

void writeTextFile(const std::filesystem::path& path, const std::string& content) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    TEST_CHECK_MSG(bool(out), "failed to create test fixture file");
    out << content;
}

void textureLoaderResolvesPortableSidecar() {
    const auto fixtureRoot = std::filesystem::current_path() / "tmp" / "tests" / "texture_loader";
    std::filesystem::remove_all(fixtureRoot);
    std::filesystem::create_directories(fixtureRoot);

    const auto requestedColor = fixtureRoot / "wood.jpg";
    const auto requestedMask = fixtureRoot / "leaf_mask.png";
    const auto colorSidecar = fixtureRoot / "wood.ppm";
    const auto maskSidecar = fixtureRoot / "leaf_mask.pgm";

    writeTextFile(colorSidecar,
                  "P3\n"
                  "1 1\n"
                  "255\n"
                  "255 255 255\n");
    writeTextFile(maskSidecar,
                  "P2\n"
                  "1 1\n"
                  "255\n"
                  "255\n");

    TEST_CHECK(resolveTextureAssetPath(requestedColor, pt::TextureUsage::color) == colorSidecar);
    TEST_CHECK(resolveTextureAssetPath(requestedMask, pt::TextureUsage::scalar) == maskSidecar);

    const pt::TextureImage colorImage = loadTextureImage(colorSidecar, pt::TextureUsage::color);
    const pt::TextureImage maskImage = loadTextureImage(maskSidecar, pt::TextureUsage::scalar);
    TEST_CHECK(!colorImage.empty());
    TEST_CHECK(!maskImage.empty());

    const pt::Color sampled = colorImage.sampleColor({0.5, 0.5});
    TEST_CHECK(sampled.x > 0.9);
    TEST_CHECK(sampled.y > 0.9);
    TEST_CHECK(sampled.z > 0.9);
    TEST_NEAR(maskImage.sampleScalar({0.5, 0.5}), 1.0, 1.0e-6);
}

void livingRoomSceneLoadsPortableTextures() {
    pt::CommandContext context;
    context.repoRoot = std::filesystem::weakly_canonical(std::filesystem::path(__FILE__)).parent_path().parent_path().parent_path();
    context.outputRoot = context.repoRoot / "output";
    context.tempRoot = context.repoRoot / "tmp";
    context.hardwareLabel = "test";

    pt::RenderRequest request;
    request.sceneId = "living-room";

    const pt::SceneValidationReport report = validateSceneRequest(context, request);
    pt::Scene scene = buildScene(report);

    const auto& leaves = scene.materials.at("Leaves");
    const auto& floor = scene.materials.at("Floor");
    const auto& tableWood = scene.materials.at("TableWood");
    const auto& painting = scene.materials.at("Painting");

    TEST_CHECK(report.warnings.empty());
    TEST_CHECK(scene.hasEnvironmentLight);
    TEST_CHECK(scene.environmentRadiance.x > 0.0);
    TEST_CHECK(!leaves.mapKdImage.empty());
    TEST_CHECK(!leaves.mapDImage.empty());
    TEST_CHECK(!floor.mapKdImage.empty());
    TEST_CHECK(!tableWood.mapKdImage.empty());
    TEST_CHECK(!painting.mapKdImage.empty());
}

}  // namespace

int main() {
    textureLoaderResolvesPortableSidecar();
    livingRoomSceneLoadsPortableTextures();
}
