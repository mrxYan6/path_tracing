#include "path_tracer/accel/intersector.h"

namespace pt {

void HitRecord::setFaceNormal(const Ray& ray, const Vec3& outwardNormal, const Vec3& shadingNormal) {
    frontFace = dot(ray.direction, outwardNormal) < 0.0;
    geometricNormal = frontFace ? outwardNormal : -outwardNormal;
    normal = frontFace ? shadingNormal : -shadingNormal;
}

}  // namespace pt
