#include "path_tracer/sampling/light_sampler.h"

#include "path_tracer/integrator/transport_common.h"

#include <algorithm>
#include <cmath>

namespace pt {

namespace {

double triangleArea(const Triangle& triangle) {
    return 0.5 * length(cross(triangle.b - triangle.a, triangle.c - triangle.a));
}

Point3 sampleTrianglePoint(const Triangle& triangle, Rng& rng) {
    const double u1 = rng.uniform();
    const double u2 = rng.uniform();
    const double sqrtU1 = std::sqrt(u1);
    const double b0 = 1.0 - sqrtU1;
    const double b1 = sqrtU1 * (1.0 - u2);
    const double b2 = sqrtU1 * u2;
    return b0 * triangle.a + b1 * triangle.b + b2 * triangle.c;
}

}  // namespace

LightSampler::LightSampler(const Scene& scene) : scene_(scene) {
    triangleToEmitter_.assign(scene_.triangles.size(), -1);
    for (const SamplableEmitter& emitter : scene_.emitters) {
        if (emitter.eligibility != EmitterEligibility::Active || emitter.totalArea <= 0.0 || emitter.importanceWeight <= 0.0) {
            continue;
        }
        const int emitterIndex = int(&emitter - scene_.emitters.data());
        activeEmitters_.push_back(&emitter);
        totalImportance_ += emitter.importanceWeight;
        emitterCdf_.push_back(totalImportance_);
        for (int triangleIndex : emitter.triangleIndices) {
            if (triangleIndex >= 0 && triangleIndex < int(triangleToEmitter_.size())) {
                triangleToEmitter_[triangleIndex] = emitterIndex;
            }
        }
    }
}

bool LightSampler::empty() const {
    return activeEmitters_.empty();
}

bool LightSampler::hasEmitterStrategy() const {
    return !activeEmitters_.empty();
}

int LightSampler::activeEmitterCount() const {
    return int(activeEmitters_.size());
}

const SamplableEmitter* LightSampler::sampleEmitter(Rng& rng) const {
    if (emitterCdf_.empty() || totalImportance_ <= 0.0) {
        return nullptr;
    }
    const double target = rng.uniform() * totalImportance_;
    const auto it = std::lower_bound(emitterCdf_.begin(), emitterCdf_.end(), target);
    const int index = int(it - emitterCdf_.begin());
    return activeEmitters_[std::min(index, int(activeEmitters_.size()) - 1)];
}

double LightSampler::emitterSelectionPdf(const SamplableEmitter& emitter) const {
    if (totalImportance_ <= 0.0) {
        return 0.0;
    }
    return emitter.importanceWeight / totalImportance_;
}

LightSample LightSampler::sampleTriangle(const SamplableEmitter& emitter, const Point3& origin, Rng& rng) const {
    LightSample sample;
    if (emitter.triangleIndices.empty() || emitter.totalArea <= 0.0) {
        return sample;
    }

    const double target = rng.uniform() * emitter.totalArea;
    double cdf = 0.0;
    int triangleIndex = emitter.triangleIndices.back();
    for (int candidateIndex : emitter.triangleIndices) {
        cdf += triangleArea(scene_.triangles[candidateIndex]);
        if (target <= cdf) {
            triangleIndex = candidateIndex;
            break;
        }
    }

    const Triangle& triangle = scene_.triangles[triangleIndex];
    sample.emitter = &emitter;
    sample.triangle = &triangle;
    sample.triangleIndex = triangleIndex;
    sample.position = sampleTrianglePoint(triangle, rng);
    sample.normal = triangle.normal;
    sample.radiance = emitter.radiance;
    sample.areaPdf = emitterSelectionPdf(emitter) / emitter.totalArea;

    const Vec3 toLight = sample.position - origin;
    const double distanceSquared = lengthSquared(toLight);
    if (distanceSquared <= 1.0e-12) {
        return sample;
    }

    const Vec3 wi = normalized(toLight);
    const double cosLight = std::abs(dot(sample.normal, -wi));
    if (cosLight <= 1.0e-12 || sample.areaPdf <= 0.0) {
        return sample;
    }

    sample.solidAnglePdf = sample.areaPdf * distanceSquared / cosLight;
    sample.valid = sample.solidAnglePdf > 0.0;
    return sample;
}

LightSample LightSampler::sample(const Point3& origin, Rng& rng) const {
    const SamplableEmitter* emitter = sampleEmitter(rng);
    if (emitter == nullptr) {
        return {};
    }
    return sampleTriangle(*emitter, origin, rng);
}

EmitterRaySample LightSampler::sampleRay(Rng& rng) const {
    EmitterRaySample sample;
    const SamplableEmitter* emitter = sampleEmitter(rng);
    if (emitter == nullptr || emitter->triangleIndices.empty() || emitter->totalArea <= 0.0) {
        return sample;
    }

    const double target = rng.uniform() * emitter->totalArea;
    double cdf = 0.0;
    int triangleIndex = emitter->triangleIndices.back();
    for (int candidateIndex : emitter->triangleIndices) {
        cdf += triangleArea(scene_.triangles[candidateIndex]);
        if (target <= cdf) {
            triangleIndex = candidateIndex;
            break;
        }
    }

    const Triangle& triangle = scene_.triangles[triangleIndex];
    sample.emitter = emitter;
    sample.triangle = &triangle;
    sample.triangleIndex = triangleIndex;
    sample.position = sampleTrianglePoint(triangle, rng);
    sample.normal = triangle.normal;
    sample.radiance = emitter->radiance;
    sample.areaPdf = emitterSelectionPdf(*emitter) / emitter->totalArea;
    const Vec3 emissionNormal = rng.uniform() < 0.5 ? sample.normal : -sample.normal;
    const Vec3 local = transport::sampleCosineHemisphere(rng);
    sample.direction = transport::toWorld(local, emissionNormal);
    sample.directionPdf = 0.5 * std::abs(dot(sample.normal, sample.direction)) / std::numbers::pi;
    sample.valid = sample.areaPdf > 0.0 && sample.directionPdf > 0.0;
    return sample;
}

double LightSampler::pdf(const Point3& origin, const HitRecord& hit) const {
    if (hit.triangleIndex < 0 || hit.triangleIndex >= int(triangleToEmitter_.size())) {
        return 0.0;
    }
    const int emitterIndex = triangleToEmitter_[hit.triangleIndex];
    if (emitterIndex < 0 || emitterIndex >= int(scene_.emitters.size())) {
        return 0.0;
    }

    const SamplableEmitter& emitter = scene_.emitters[emitterIndex];
    if (emitter.totalArea <= 0.0) {
        return 0.0;
    }

    const Vec3 toLight = hit.point - origin;
    const double distanceSquared = lengthSquared(toLight);
    if (distanceSquared <= 1.0e-12) {
        return 0.0;
    }

    const Vec3 wi = normalized(toLight);
    const double cosLight = std::abs(dot(hit.geometricNormal, -wi));
    if (cosLight <= 1.0e-12) {
        return 0.0;
    }

    const double areaPdf = emitterSelectionPdf(emitter) / emitter.totalArea;
    return areaPdf * distanceSquared / cosLight;
}

bool LightSampler::canSampleTriangle(int triangleIndex) const {
    return triangleIndex >= 0
        && triangleIndex < int(triangleToEmitter_.size())
        && triangleToEmitter_[triangleIndex] >= 0;
}

}  // namespace pt
