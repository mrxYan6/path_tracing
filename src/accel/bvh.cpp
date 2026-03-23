#include "path_tracer/accel/bvh.h"

#include <algorithm>
#include <array>
#include <limits>
#include <numeric>

namespace pt {

namespace {

Vec3 interpolateNormal(const Triangle& triangle, double bary0, double bary1, double bary2) {
    if (!triangle.hasVertexNormals) {
        return triangle.normal;
    }
    return normalized(bary0 * triangle.na + bary1 * triangle.nb + bary2 * triangle.nc);
}

TexCoord interpolateTexCoord(const Triangle& triangle, double bary0, double bary1, double bary2) {
    if (!triangle.hasTexCoords) {
        return {};
    }
    return TexCoord {
        bary0 * triangle.ta.u + bary1 * triangle.tb.u + bary2 * triangle.tc.u,
        bary0 * triangle.ta.v + bary1 * triangle.tb.v + bary2 * triangle.tc.v,
    };
}

}  // namespace

void Aabb::expand(const Point3& point) {
    min.x = std::min(min.x, point.x);
    min.y = std::min(min.y, point.y);
    min.z = std::min(min.z, point.z);
    max.x = std::max(max.x, point.x);
    max.y = std::max(max.y, point.y);
    max.z = std::max(max.z, point.z);
}

void Aabb::expand(const Aabb& box) {
    expand(box.min);
    expand(box.max);
}

bool Aabb::intersect(const Ray& ray, Interval interval) const {
    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(ray.direction[axis]) < 1.0e-12) {
            if (ray.origin[axis] < min[axis] || ray.origin[axis] > max[axis]) {
                return false;
            }
            continue;
        }
        const double invD = 1.0 / ray.direction[axis];
        double t0 = (min[axis] - ray.origin[axis]) * invD;
        double t1 = (max[axis] - ray.origin[axis]) * invD;
        if (invD < 0.0) {
            std::swap(t0, t1);
        }
        interval.min = std::max(interval.min, t0);
        interval.max = std::min(interval.max, t1);
        if (interval.max < interval.min) {
            return false;
        }
    }
    return true;
}

Bvh::Bvh(const Scene& scene) : scene_(scene) {
    indices_.resize(scene_.triangles.size());
    std::iota(indices_.begin(), indices_.end(), 0);
    boxes_.reserve(scene_.triangles.size());
    for (const Triangle& triangle : scene_.triangles) {
        boxes_.push_back(triangleBounds(triangle));
    }
    if (!indices_.empty()) {
        buildNode(0, int(indices_.size()));
    }
}

int Bvh::buildNode(int start, int end) {
    Node node;
    node.start = start;
    node.count = end - start;
    node.bounds = computeBounds(start, end);
    const int newId = int(nodes_.size());
    nodes_.push_back(node);

    if (node.count <= 4) {
        nodes_[newId].leaf = true;
        return newId;
    }

    Vec3 extent = node.bounds.max - node.bounds.min;
    int axis = 0;
    if (extent.y > extent.x && extent.y >= extent.z) {
        axis = 1;
    } else if (extent.z > extent.x && extent.z >= extent.y) {
        axis = 2;
    }
    const int mid = start + node.count / 2;
    std::nth_element(indices_.begin() + start, indices_.begin() + mid, indices_.begin() + end,
        [&](int lhs, int rhs) {
            const Aabb& leftBox = boxes_[lhs];
            const Aabb& rightBox = boxes_[rhs];
            const double leftCentroid = (leftBox.min[axis] + leftBox.max[axis]) * 0.5;
            const double rightCentroid = (rightBox.min[axis] + rightBox.max[axis]) * 0.5;
            return leftCentroid < rightCentroid;
        });

    nodes_[newId].left = buildNode(start, mid);
    nodes_[newId].right = buildNode(mid, end);
    return newId;
}

Aabb Bvh::computeBounds(int start, int end) const {
    Aabb bounds;
    for (int i = start; i < end; ++i) {
        bounds.expand(boxes_[indices_[i]]);
    }
    return bounds;
}

Aabb Bvh::triangleBounds(const Triangle& triangle) const {
    Aabb bounds;
    bounds.expand(triangle.a);
    bounds.expand(triangle.b);
    bounds.expand(triangle.c);
    return bounds;
}

bool Bvh::intersectTriangle(int triangleIndex, const Ray& ray, const Interval& interval, HitRecord& hit) const {
    const Triangle& triangle = scene_.triangles.at(triangleIndex);
    const Vec3 edge1 = triangle.b - triangle.a;
    const Vec3 edge2 = triangle.c - triangle.a;
    const Vec3 pvec = cross(ray.direction, edge2);
    const double det = dot(edge1, pvec);
    if (std::abs(det) < 1.0e-10) {
        return false;
    }
    const double invDet = 1.0 / det;
    const Vec3 tvec = ray.origin - triangle.a;
    const double u = dot(tvec, pvec) * invDet;
    if (u < 0.0 || u > 1.0) {
        return false;
    }
    const Vec3 qvec = cross(tvec, edge1);
    const double v = dot(ray.direction, qvec) * invDet;
    if (v < 0.0 || u + v > 1.0) {
        return false;
    }
    const double t = dot(edge2, qvec) * invDet;
    if (!interval.contains(t)) {
        return false;
    }

    const double bary0 = 1.0 - u - v;
    const Vec3 shadingNormal = interpolateNormal(triangle, bary0, u, v);
    hit.distance = t;
    hit.point = ray.at(t);
    hit.texCoord = interpolateTexCoord(triangle, bary0, u, v);
    hit.triangleIndex = triangleIndex;
    hit.triangle = &triangle;
    hit.setFaceNormal(ray, triangle.normal, shadingNormal);
    hit.material = scene_.findMaterial(triangle.materialName);
    return hit.material != nullptr;
}

bool Bvh::intersect(const Ray& ray, const Interval& interval, HitRecord& hit) const {
    if (nodes_.empty()) {
        return false;
    }

    std::array<int, 128> stack {};
    int stackSize = 0;
    stack[stackSize++] = 0;
    bool anyHit = false;
    double closest = interval.max;

    while (stackSize > 0) {
        const Node& node = nodes_[stack[--stackSize]];
        if (!node.bounds.intersect(ray, Interval {interval.min, closest})) {
            continue;
        }
        if (node.leaf) {
            for (int i = 0; i < node.count; ++i) {
                HitRecord candidate;
                if (intersectTriangle(indices_[node.start + i], ray, Interval {interval.min, closest}, candidate)) {
                    anyHit = true;
                    closest = candidate.distance;
                    hit = candidate;
                }
            }
            continue;
        }
        if (node.left >= 0) {
            stack[stackSize++] = node.left;
        }
        if (node.right >= 0) {
            stack[stackSize++] = node.right;
        }
    }

    return anyHit;
}

}  // namespace pt
