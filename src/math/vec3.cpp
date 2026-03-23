#include "path_tracer/math/vec3.h"

#include <algorithm>
#include <cmath>
#include <ostream>
#include <stdexcept>

namespace pt {

double Vec3::operator[](int index) const {
    switch (index) {
    case 0: return x;
    case 1: return y;
    case 2: return z;
    default: throw std::out_of_range("Vec3 index out of range");
    }
}

double& Vec3::operator[](int index) {
    switch (index) {
    case 0: return x;
    case 1: return y;
    case 2: return z;
    default: throw std::out_of_range("Vec3 index out of range");
    }
}

Vec3& Vec3::operator+=(const Vec3& rhs) {
    x += rhs.x;
    y += rhs.y;
    z += rhs.z;
    return *this;
}

Vec3& Vec3::operator-=(const Vec3& rhs) {
    x -= rhs.x;
    y -= rhs.y;
    z -= rhs.z;
    return *this;
}

Vec3& Vec3::operator*=(double scalar) {
    x *= scalar;
    y *= scalar;
    z *= scalar;
    return *this;
}

Vec3& Vec3::operator/=(double scalar) {
    const double inv = 1.0 / scalar;
    return (*this *= inv);
}

Vec3 operator+(Vec3 lhs, const Vec3& rhs) { return lhs += rhs; }
Vec3 operator-(Vec3 lhs, const Vec3& rhs) { return lhs -= rhs; }
Vec3 operator*(Vec3 lhs, double scalar) { return lhs *= scalar; }
Vec3 operator*(double scalar, Vec3 rhs) { return rhs *= scalar; }
Vec3 operator/(Vec3 lhs, double scalar) { return lhs /= scalar; }
Vec3 operator-(const Vec3& value) { return Vec3 {-value.x, -value.y, -value.z}; }

double dot(const Vec3& lhs, const Vec3& rhs) {
    return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
}

Vec3 cross(const Vec3& lhs, const Vec3& rhs) {
    return Vec3 {
        lhs.y * rhs.z - lhs.z * rhs.y,
        lhs.z * rhs.x - lhs.x * rhs.z,
        lhs.x * rhs.y - lhs.y * rhs.x,
    };
}

double lengthSquared(const Vec3& value) {
    return dot(value, value);
}

double length(const Vec3& value) {
    return std::sqrt(lengthSquared(value));
}

Vec3 normalized(const Vec3& value) {
    const double len = length(value);
    if (len == 0.0) {
        return value;
    }
    return value / len;
}

Color hadamard(const Color& lhs, const Color& rhs) {
    return Color {lhs.x * rhs.x, lhs.y * rhs.y, lhs.z * rhs.z};
}

double luminance(const Color& color) {
    return 0.2126 * color.x + 0.7152 * color.y + 0.0722 * color.z;
}

Color clampColor(const Color& color, double minValue, double maxValue) {
    return Color {
        std::clamp(color.x, minValue, maxValue),
        std::clamp(color.y, minValue, maxValue),
        std::clamp(color.z, minValue, maxValue),
    };
}

std::ostream& operator<<(std::ostream& os, const Vec3& value) {
    os << value.x << ',' << value.y << ',' << value.z;
    return os;
}

}  // namespace pt
