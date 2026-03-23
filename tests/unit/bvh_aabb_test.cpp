#include "path_tracer/accel/bvh.h"
#include "test_support.h"

namespace {

void degenerateSlabStillIntersects() {
    pt::Aabb box;
    box.min = {0.0, 0.0, 0.0};
    box.max = {1.0, 0.0, 1.0};

    pt::Ray ray;
    ray.origin = {0.5, 1.0, 0.5};
    ray.direction = normalized(pt::Vec3 {0.0, -1.0, 0.0});

    TEST_CHECK(box.intersect(ray, pt::Interval {}));
}

void parallelRayOutsideDegenerateSlabMisses() {
    pt::Aabb box;
    box.min = {0.0, 0.0, 0.0};
    box.max = {1.0, 0.0, 1.0};

    pt::Ray ray;
    ray.origin = {0.5, 1.0, 1.5};
    ray.direction = normalized(pt::Vec3 {1.0, 0.0, 0.0});

    TEST_CHECK(!box.intersect(ray, pt::Interval {}));
}

}  // namespace

int main() {
    degenerateSlabStillIntersects();
    parallelRayOutsideDegenerateSlabMisses();
}
