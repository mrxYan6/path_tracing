#include "path_tracer/io/xml_scene_parser.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

#include <filesystem>
#include <fstream>

int main() {
    const pt::SceneDescription description = pt::parseSceneDescription(test_support::sceneXml("cornell-box"));
    TEST_CHECK(description.camera.width == 1024);
    TEST_CHECK(description.camera.height == 1024);
    TEST_NEAR(description.camera.fovXDegrees, 19.5, 1.0e-6);
    TEST_CHECK(description.lights.size() == 1);
    TEST_CHECK(description.lights.front().materialName == "Light1");
    TEST_NEAR(description.lights.front().radiance.x, 34.0, 1.0e-6);

    const std::filesystem::path tempRoot = test_support::repoRoot() / "tmp" / "xml_scene_parser_test";
    std::filesystem::create_directories(tempRoot);
    const std::filesystem::path xmlPath = tempRoot / "trimmed-light.xml";
    {
        std::ofstream out(xmlPath);
        out << "<scene>\n";
        out << "  <camera width=\"16\" height=\"8\" fovx=\"45\" />\n";
        out << "  <eye x=\"0\" y=\"1\" z=\"2\" />\n";
        out << "  <lookat x=\"0\" y=\"0\" z=\"0\" />\n";
        out << "  <up x=\"0\" y=\"1\" z=\"0\" />\n";
        out << "  <light mtlname=\"  GlowPanel  \" radiance=\"1,2,3\" />\n";
        out << "</scene>\n";
    }

    const pt::SceneDescription trimmed = pt::parseSceneDescription(xmlPath);
    TEST_CHECK(trimmed.lights.size() == 1);
    TEST_CHECK(trimmed.lights.front().materialName == "GlowPanel");
    TEST_NEAR(trimmed.lights.front().radiance.y, 2.0, 1.0e-6);
    return 0;
}
