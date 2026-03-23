#include "path_tracer/accel/intersector.h"
#include "path_tracer/sampling/light_sampler.h"
#include "path_tracer/sampling/rng.h"

#include "../test_support.h"

int main() {
    pt::Scene scene;
    scene.materials["Light"].name = "Light";

    pt::Triangle triangle;
    triangle.a = pt::Point3 {-0.5, 1.0, -0.5};
    triangle.b = pt::Point3 {0.5, 1.0, -0.5};
    triangle.c = pt::Point3 {-0.5, 1.0, 0.5};
    triangle.normal = pt::normalized(pt::cross(triangle.b - triangle.a, triangle.c - triangle.a));
    triangle.materialName = "Light";
    scene.triangles.push_back(triangle);

    pt::SamplableEmitter emitter;
    emitter.emitterId = 0;
    emitter.materialName = "Light";
    emitter.radiance = pt::Color {10.0, 10.0, 10.0};
    emitter.triangleIndices.push_back(0);
    emitter.totalArea = 0.5;
    emitter.importanceWeight = 5.0;
    scene.emitters.push_back(emitter);

    const pt::LightSampler sampler(scene);
    TEST_CHECK(!sampler.empty());
    TEST_CHECK(sampler.activeEmitterCount() == 1);

    pt::Rng rng(7);
    const pt::Point3 origin {0.0, 0.0, 0.0};
    const pt::LightSample sample = sampler.sample(origin, rng);
    TEST_CHECK(sample.valid);
    TEST_NEAR(sample.areaPdf, 2.0, 1.0e-9);
    TEST_CHECK(sample.solidAnglePdf > 0.0);

    pt::HitRecord hit;
    hit.point = sample.position;
    hit.geometricNormal = sample.normal;
    hit.triangleIndex = sample.triangleIndex;
    const double pdf = sampler.pdf(origin, hit);
    TEST_NEAR(pdf, sample.solidAnglePdf, 1.0e-9);
    return 0;
}
