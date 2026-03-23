#pragma once

#include "path_tracer/accel/intersector.h"
#include "path_tracer/scene/scene.h"
#include "path_tracer/sampling/rng.h"

#include <vector>

namespace pt {

struct LightSample {
    const SamplableEmitter* emitter {nullptr};
    const Triangle* triangle {nullptr};
    int triangleIndex {-1};
    Point3 position;
    Vec3 normal;
    Color radiance;
    double areaPdf {0.0};
    double solidAnglePdf {0.0};
    bool valid {false};
};

struct EmitterRaySample {
    const SamplableEmitter* emitter {nullptr};
    const Triangle* triangle {nullptr};
    int triangleIndex {-1};
    Point3 position;
    Vec3 normal;
    Vec3 direction;
    Color radiance;
    double areaPdf {0.0};
    double directionPdf {0.0};
    bool valid {false};
};

class LightSampler {
public:
    explicit LightSampler(const Scene& scene);

    [[nodiscard]] bool empty() const;
    [[nodiscard]] bool hasEmitterStrategy() const;
    [[nodiscard]] int activeEmitterCount() const;
    [[nodiscard]] LightSample sample(const Point3& origin, Rng& rng) const;
    [[nodiscard]] EmitterRaySample sampleRay(Rng& rng) const;
    [[nodiscard]] double pdf(const Point3& origin, const HitRecord& hit) const;
    [[nodiscard]] bool canSampleTriangle(int triangleIndex) const;

private:
    struct TriangleEntry {
        const SamplableEmitter* emitter {nullptr};
        int triangleIndex {-1};
        double area {0.0};
    };

    const Scene& scene_;
    std::vector<const SamplableEmitter*> activeEmitters_;
    std::vector<double> emitterCdf_;
    std::vector<int> triangleToEmitter_;
    double totalImportance_ {0.0};

    [[nodiscard]] const SamplableEmitter* sampleEmitter(Rng& rng) const;
    [[nodiscard]] double emitterSelectionPdf(const SamplableEmitter& emitter) const;
    [[nodiscard]] LightSample sampleTriangle(const SamplableEmitter& emitter, const Point3& origin, Rng& rng) const;
};

}  // namespace pt
