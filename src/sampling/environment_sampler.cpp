#include "path_tracer/sampling/environment_sampler.h"

#include <cmath>
#include <numbers>

namespace pt {

namespace {

Vec3 buildTangent(const Vec3& normal) {
    const Vec3 helper = std::abs(normal.z) < 0.999 ? Vec3 {0.0, 0.0, 1.0} : Vec3 {1.0, 0.0, 0.0};
    return normalized(cross(helper, normal));
}

Vec3 toWorld(const Vec3& local, const Vec3& normal) {
    const Vec3 tangent = buildTangent(normal);
    const Vec3 bitangent = cross(normal, tangent);
    return normalized(local.x * tangent + local.y * bitangent + local.z * normal);
}

Vec3 sampleUniformHemisphere(Rng& rng) {
    const double u1 = rng.uniform();
    const double u2 = rng.uniform();
    const double z = u1;
    const double radius = std::sqrt(std::max(0.0, 1.0 - z * z));
    const double phi = 2.0 * std::numbers::pi * u2;
    return {
        radius * std::cos(phi),
        radius * std::sin(phi),
        z,
    };
}

}  // namespace

EnvironmentSample EnvironmentSampler::sample(const Vec3& normal, Rng& rng) const {
    EnvironmentSample sample;
    sample.direction = toWorld(sampleUniformHemisphere(rng), normal);
    sample.solidAnglePdf = pdf(normal, sample.direction);
    sample.valid = sample.solidAnglePdf > 0.0;
    return sample;
}

double EnvironmentSampler::pdf(const Vec3& normal, const Vec3& direction) const {
    if (dot(normal, direction) <= 0.0) {
        return 0.0;
    }
    return 1.0 / (2.0 * std::numbers::pi);
}

}  // namespace pt
