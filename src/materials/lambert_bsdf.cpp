#include "path_tracer/materials/lambert_bsdf.h"

#include <cmath>
#include <numbers>

namespace pt {

namespace {

Vec3 buildTangent(const Vec3& normal) {
    const Vec3 helper = std::abs(normal.z) < 0.999 ? Vec3 {0.0, 0.0, 1.0} : Vec3 {1.0, 0.0, 0.0};
    return normalized(cross(helper, normal));
}

Vec3 sampleCosineHemisphere(Rng& rng) {
    const double u1 = rng.uniform();
    const double u2 = rng.uniform();
    const double radius = std::sqrt(u1);
    const double phi = 2.0 * std::numbers::pi * u2;
    return Vec3 {
        radius * std::cos(phi),
        radius * std::sin(phi),
        std::sqrt(std::max(0.0, 1.0 - u1)),
    };
}

}  // namespace

ScatterSample LambertBsdf::scatter(const HitRecord& hit, Rng& rng) const {
    ScatterSample sample;
    if (hit.material == nullptr) {
        return sample;
    }

    const Vec3 tangent = buildTangent(hit.normal);
    const Vec3 bitangent = cross(hit.normal, tangent);
    const Vec3 local = sampleCosineHemisphere(rng);
    Vec3 direction = local.x * tangent + local.y * bitangent + local.z * hit.normal;
    sample.ray.origin = hit.point + hit.geometricNormal * kRayEpsilon;
    sample.ray.direction = normalized(direction);
    sample.attenuation = hit.material->kd;
    sample.valid = true;
    return sample;
}

Color emitted(const Material& material) {
    return material.emissive ? material.emission : Color {};
}

}  // namespace pt
