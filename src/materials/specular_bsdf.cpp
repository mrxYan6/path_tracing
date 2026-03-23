#include "path_tracer/materials/specular_bsdf.h"

#include <algorithm>
#include <cmath>

namespace pt {

namespace {

Vec3 reflect(const Vec3& direction, const Vec3& normal) {
    return direction - 2.0 * dot(direction, normal) * normal;
}

Vec3 refract(const Vec3& uv, const Vec3& normal, double etaRatio) {
    const double cosTheta = std::min(dot(-uv, normal), 1.0);
    const Vec3 rOutPerp = etaRatio * (uv + cosTheta * normal);
    const Vec3 rOutParallel = -std::sqrt(std::abs(1.0 - lengthSquared(rOutPerp))) * normal;
    return rOutPerp + rOutParallel;
}

double reflectance(double cosine, double refIdx) {
    double r0 = (1.0 - refIdx) / (1.0 + refIdx);
    r0 *= r0;
    return r0 + (1.0 - r0) * std::pow(1.0 - cosine, 5.0);
}

}  // namespace

ScatterSample SpecularBsdf::scatter(const Ray& incoming, const HitRecord& hit, Rng& rng) const {
    ScatterSample sample;
    if (hit.material == nullptr) {
        return sample;
    }
    sample.valid = true;

    if (hit.material->tr > 0.0) {
        const double refractionRatio = hit.frontFace ? (1.0 / hit.material->ni) : hit.material->ni;
        const Vec3 unitDir = normalized(incoming.direction);
        const double cosTheta = std::min(dot(-unitDir, hit.normal), 1.0);
        const double sinTheta = std::sqrt(std::max(0.0, 1.0 - cosTheta * cosTheta));
        const bool cannotRefract = refractionRatio * sinTheta > 1.0;
        Vec3 direction;
        if (cannotRefract || reflectance(cosTheta, refractionRatio) > rng.uniform()) {
            direction = reflect(unitDir, hit.normal);
        } else {
            direction = refract(unitDir, hit.normal, refractionRatio);
        }
        sample.ray.origin = hit.point + direction * kRayEpsilon;
        sample.ray.direction = normalized(direction);
        sample.attenuation = Color {1.0, 1.0, 1.0};
        return sample;
    }

    sample.ray.origin = hit.point + hit.geometricNormal * kRayEpsilon;
    sample.ray.direction = normalized(reflect(normalized(incoming.direction), hit.normal));
    sample.attenuation = luminance(hit.material->ks) > 0.0 ? hit.material->ks : hit.material->kd;
    return sample;
}

}  // namespace pt
