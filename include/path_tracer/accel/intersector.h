#pragma once

#include "path_tracer/core/ray.h"
#include "path_tracer/scene/scene.h"

namespace pt {

struct HitRecord {
    double distance {0.0};
    Point3 point;
    Vec3 normal;
    Vec3 geometricNormal;
    TexCoord texCoord;
    bool frontFace {true};
    int triangleIndex {-1};
    const Triangle* triangle {nullptr};
    const Material* material {nullptr};

    void setFaceNormal(const Ray& ray, const Vec3& outwardNormal, const Vec3& shadingNormal);
};

class Intersector {
public:
    virtual ~Intersector() = default;

    [[nodiscard]] virtual bool intersect(const Ray& ray, const Interval& interval, HitRecord& hit) const = 0;
};

}  // namespace pt
