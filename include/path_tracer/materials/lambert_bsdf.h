#pragma once

#include "path_tracer/accel/intersector.h"
#include "path_tracer/sampling/rng.h"

namespace pt {

struct ScatterSample {
    Ray ray;
    Color attenuation;
    bool valid {false};
};

class LambertBsdf {
public:
    ScatterSample scatter(const HitRecord& hit, Rng& rng) const;
};

Color emitted(const Material& material);

}  // namespace pt
