#pragma once

#include "path_tracer/math/vec3.h"
#include "path_tracer/sampling/rng.h"

namespace pt {

struct EnvironmentSample {
    Vec3 direction;
    double solidAnglePdf {0.0};
    bool valid {false};
};

class EnvironmentSampler {
public:
    EnvironmentSampler() = default;

    [[nodiscard]] EnvironmentSample sample(const Vec3& normal, Rng& rng) const;
    [[nodiscard]] double pdf(const Vec3& normal, const Vec3& direction) const;
};

}  // namespace pt
