#pragma once

#include "path_tracer/accel/intersector.h"
#include "path_tracer/core/render_request.h"
#include "path_tracer/scene/scene.h"
#include "path_tracer/sampling/light_sampler.h"
#include "path_tracer/sampling/rng.h"

namespace pt::transport {

inline constexpr double kRayEpsilon = 1.0e-4;

struct CameraFrame {
    Point3 origin;
    Point3 lowerLeft;
    Vec3 horizontal;
    Vec3 vertical;
};

struct SurfaceSample {
    Color kd;
    Color ks;
    double ns {10.0};
    double opacity {1.0};
    double tr {0.0};
    double ni {1.5};
    bool emissive {false};
    Color emission;
};

struct BsdfSample {
    Ray ray;
    Color attenuation;
    double pdf {0.0};
    bool valid {false};
    bool delta {false};
};

CameraFrame buildCameraFrame(const Camera& camera);
Ray generateRay(const CameraFrame& frame, double u, double v);

Vec3 buildTangent(const Vec3& normal);
Vec3 toWorld(const Vec3& local, const Vec3& normal);
Vec3 sampleCosineHemisphere(Rng& rng);

SurfaceSample evaluateSurface(const HitRecord& hit);
bool surfacePassesOpacity(const SurfaceSample& surface, Rng& rng);
bool isDielectric(const SurfaceSample& surface);
bool isDeltaMirror(const SurfaceSample& surface);
bool isDeltaSurface(const SurfaceSample& surface);

Color surfaceBrdf(const SurfaceSample& surface, const Vec3& normal, const Vec3& wi, const Vec3& wo);
double surfacePdf(const SurfaceSample& surface, const Vec3& normal, const Vec3& wi, const Vec3& wo);
// The shared BSDF sampler is used by both the legacy path tracer and BDPT so
// fixed-seed behavior stays aligned across transport modes.
BsdfSample sampleSurface(const Ray& incoming, const HitRecord& hit, const SurfaceSample& surface, Rng& rng);
bool continuePath(Color& throughput, int depth, Rng& rng);

// This preserves the current path-tracing estimator while exposing the same
// surface/light helpers to alternative integrators.
Color tracePathSample(const Intersector& intersector,
                      const Scene& scene,
                      const Ray& startRay,
                      int maxDepth,
                      DirectLightMode directLightMode,
                      Rng& rng,
                      const LightSampler& lightSampler);

}  // namespace pt::transport
