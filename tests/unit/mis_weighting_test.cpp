#include "path_tracer/sampling/environment_sampler.h"
#include "path_tracer/sampling/light_sampler.h"
#include "path_tracer/sampling/mis.h"
#include "path_tracer/sampling/rng.h"

#include "../test_support.h"

#include <cmath>
#include <numbers>

int main() {
    TEST_NEAR(pt::balanceHeuristic(1.0, 3.0), 0.25, 1.0e-9);
    TEST_NEAR(pt::balanceHeuristic(2.0, 2.0), 0.5, 1.0e-9);
    TEST_NEAR(pt::balanceHeuristic(0.0, 2.0), 0.0, 1.0e-9);

    pt::EnvironmentSampler environmentSampler;
    pt::Rng rng(9);
    const pt::Vec3 normal {0.0, 1.0, 0.0};
    const pt::EnvironmentSample environmentSample = environmentSampler.sample(normal, rng);
    TEST_CHECK(environmentSample.valid);
    TEST_NEAR(environmentSampler.pdf(normal, pt::Vec3 {0.0, 1.0, 0.0}),
              1.0 / (2.0 * std::numbers::pi),
              1.0e-9);
    TEST_NEAR(environmentSampler.pdf(normal, pt::Vec3 {0.0, -1.0, 0.0}), 0.0, 1.0e-9);

    pt::Scene scene;
    pt::Triangle triangle;
    triangle.a = pt::Point3 {-0.5, 1.0, -0.5};
    triangle.b = pt::Point3 {0.5, 1.0, -0.5};
    triangle.c = pt::Point3 {-0.5, 1.0, 0.5};
    triangle.normal = pt::normalized(pt::cross(triangle.b - triangle.a, triangle.c - triangle.a));
    triangle.materialName = "Light";
    scene.triangles.push_back(triangle);

    pt::SamplableEmitter emitter;
    emitter.materialName = "Light";
    emitter.radiance = pt::Color {10.0, 10.0, 10.0};
    emitter.triangleIndices.push_back(0);
    emitter.totalArea = 0.5;
    emitter.importanceWeight = 5.0;
    scene.emitters.push_back(emitter);

    const pt::LightSampler lightSampler(scene);
    TEST_CHECK(lightSampler.hasEmitterStrategy());
    TEST_CHECK(lightSampler.canSampleTriangle(0));
    TEST_CHECK(!lightSampler.canSampleTriangle(1));

    const pt::LightSample lightSample = lightSampler.sample(pt::Point3 {0.0, 0.0, 0.0}, rng);
    TEST_CHECK(lightSample.valid);
    TEST_NEAR(pt::balanceHeuristic(lightSample.solidAnglePdf, lightSample.solidAnglePdf), 0.5, 1.0e-9);
    return 0;
}
