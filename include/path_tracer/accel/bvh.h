#pragma once

#include "path_tracer/accel/intersector.h"

#include <array>
#include <vector>

namespace pt {

struct Aabb {
    Point3 min {1.0e30, 1.0e30, 1.0e30};
    Point3 max {-1.0e30, -1.0e30, -1.0e30};

    void expand(const Point3& point);
    void expand(const Aabb& box);
    [[nodiscard]] bool intersect(const Ray& ray, Interval interval) const;
};

class Bvh final : public Intersector {
public:
    explicit Bvh(const Scene& scene);

    [[nodiscard]] bool intersect(const Ray& ray, const Interval& interval, HitRecord& hit) const override;

private:
    struct Node {
        Aabb bounds;
        int left {-1};
        int right {-1};
        int start {0};
        int count {0};
        bool leaf {false};
    };

    const Scene& scene_;
    std::vector<int> indices_;
    std::vector<Aabb> boxes_;
    std::vector<Node> nodes_;

    int buildNode(int start, int end);
    [[nodiscard]] Aabb computeBounds(int start, int end) const;
    [[nodiscard]] Aabb triangleBounds(const Triangle& triangle) const;
    [[nodiscard]] bool intersectTriangle(int triangleIndex, const Ray& ray, const Interval& interval, HitRecord& hit) const;
};

}  // namespace pt
