#pragma once

#include "path_tracer/math/vec3.h"

#include <cstdint>

namespace pt {

class Rng {
public:
    explicit Rng(std::uint64_t seed = 0);

    double uniform();
    std::uint64_t nextU64();
    Vec3 randomInUnitSphere();
    Vec3 randomUnitVector();

private:
    std::uint64_t state_;
};

}  // namespace pt
