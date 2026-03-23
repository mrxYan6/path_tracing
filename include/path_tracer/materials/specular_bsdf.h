#pragma once

#include "path_tracer/accel/intersector.h"
#include "path_tracer/materials/lambert_bsdf.h"
#include "path_tracer/sampling/rng.h"

namespace pt {

class SpecularBsdf {
public:
    ScatterSample scatter(const Ray& incoming, const HitRecord& hit, Rng& rng) const;
};

}  // namespace pt
