#include "path_tracer/io/obj_mtl_loader.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

#include <filesystem>
#include <fstream>

int main() {
    pt::SceneGeometry geometry = pt::loadSceneGeometry(
        test_support::sceneObj("cornell-box"),
        test_support::sceneMtl("cornell-box"));
    TEST_CHECK(!geometry.triangles.empty());
    TEST_CHECK(geometry.materials.contains("Light1"));
    TEST_CHECK(geometry.materials.contains("Bunny"));

    pt::SceneGeometry livingRoom = pt::loadSceneGeometry(
        test_support::sceneObj("living-room"),
        test_support::sceneMtl("living-room"));
    TEST_CHECK(livingRoom.materials.contains("Leaves"));
    TEST_CHECK(livingRoom.materials.at("Leaves").mapKd.filename() == "leaf.png");
    TEST_CHECK(livingRoom.materials.at("Leaves").mapD.filename() == "leaf_mask.png");
    TEST_CHECK(livingRoom.materials.at("Glass").tr > 0.0);

    bool foundTexturedLeaf = false;
    for (const pt::Triangle& triangle : livingRoom.triangles) {
        if (triangle.materialName == "Leaves" && triangle.hasTexCoords && triangle.hasVertexNormals) {
            foundTexturedLeaf = true;
            break;
        }
    }
    TEST_CHECK(foundTexturedLeaf);

    const std::filesystem::path tempRoot = test_support::repoRoot() / "tmp" / "obj_mtl_loader_test";
    std::filesystem::create_directories(tempRoot);
    const std::filesystem::path mtlPath = tempRoot / "placeholder.mtl";
    const std::filesystem::path objPath = tempRoot / "placeholder.obj";
    {
        std::ofstream out(mtlPath);
        out << "newmtl DiffuseOnly\n";
        out << "Kd 0.8 0.8 0.8\n";
    }
    {
        std::ofstream out(objPath);
        out << "mtllib placeholder.mtl\n";
        out << "usemtl MissingGlow\n";
        out << "v 0 0 0\n";
        out << "v 1 0 0\n";
        out << "v 0 1 0\n";
        out << "f 1 2 3\n";
    }

    const pt::SceneGeometry placeholderGeometry = pt::loadSceneGeometry(objPath, mtlPath);
    TEST_CHECK(placeholderGeometry.materials.contains("MissingGlow"));
    TEST_CHECK(placeholderGeometry.materials.at("MissingGlow").name == "MissingGlow");
    TEST_CHECK(!placeholderGeometry.triangles.empty());
    TEST_CHECK(placeholderGeometry.triangles.front().materialName == "MissingGlow");
    return 0;
}
