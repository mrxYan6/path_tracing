#include "path_tracer/accel/bvh.h"
#include "path_tracer/cli/command_context.h"
#include "path_tracer/integrator/transport_common.h"
#include "path_tracer/scene/scene_validator.h"
#include "path_tracer/sampling/light_sampler.h"

#include "../integration/scene_fixture.h"
#include "../test_support.h"

int main() {
    const pt::CommandContext context = pt::CommandContext::createDefault();

    pt::RenderRequest request;
    request.scenePath = test_support::repoRoot() / "tests" / "fixtures" / "scenes" / "bdpt-corridor" / "scene.xml";
    request.sceneId = "bdpt-corridor";
    request.outputName = "bdpt_transport_probe";
    const pt::Scene scene = pt::buildScene(pt::validateSceneRequest(context, request));
    pt::LightSampler lightSampler(scene);
    TEST_CHECK(!lightSampler.empty());

    pt::Rng rng(42);
    const pt::EmitterRaySample emitterRay = lightSampler.sampleRay(rng);
    TEST_CHECK(emitterRay.valid);
    TEST_CHECK(emitterRay.areaPdf > 0.0);
    TEST_CHECK(emitterRay.directionPdf > 0.0);
    TEST_CHECK(pt::luminance(emitterRay.radiance) > 0.0);

    pt::Bvh bvh(scene);
    pt::Ray ray;
    ray.origin = scene.camera.eye;
    ray.direction = pt::normalized(scene.camera.lookAt - scene.camera.eye);
    pt::HitRecord hit;
    TEST_CHECK(bvh.intersect(ray, pt::Interval {}, hit));

    const pt::transport::SurfaceSample surface = pt::transport::evaluateSurface(hit);
    TEST_CHECK(!pt::transport::isDeltaSurface(surface));
    const pt::transport::BsdfSample scatter = pt::transport::sampleSurface(ray, hit, surface, rng);
    TEST_CHECK(scatter.valid);
    TEST_CHECK(scatter.pdf > 0.0);
    TEST_CHECK(pt::luminance(scatter.attenuation) > 0.0);
    return 0;
}
