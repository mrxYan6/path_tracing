#include "path_tracer/core/ray.h"

namespace pt {

Point3 Ray::at(double distance) const {
    return origin + direction * distance;
}

bool Interval::contains(double value) const {
    return value >= min && value <= max;
}

}  // namespace pt
