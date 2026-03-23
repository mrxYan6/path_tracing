#pragma once

#include "path_tracer/math/vec3.h"

namespace pt {

constexpr double kRayEpsilon = 1.0e-5;

struct Ray {
    Point3 origin;
    Vec3 direction;
    double time {0.0};

    [[nodiscard]] Point3 at(double distance) const;
};

struct Interval {
    double min {kRayEpsilon};
    double max {1.0e30};

    [[nodiscard]] bool contains(double value) const;
};

}  // namespace pt
