#pragma once

#include <iosfwd>

namespace pt {

struct Vec3 {
    double x {0.0};
    double y {0.0};
    double z {0.0};

    constexpr Vec3() = default;
    constexpr Vec3(double xValue, double yValue, double zValue) : x(xValue), y(yValue), z(zValue) {}

    double operator[](int index) const;
    double& operator[](int index);

    Vec3& operator+=(const Vec3& rhs);
    Vec3& operator-=(const Vec3& rhs);
    Vec3& operator*=(double scalar);
    Vec3& operator/=(double scalar);
};

using Point3 = Vec3;
using Color = Vec3;

Vec3 operator+(Vec3 lhs, const Vec3& rhs);
Vec3 operator-(Vec3 lhs, const Vec3& rhs);
Vec3 operator*(Vec3 lhs, double scalar);
Vec3 operator*(double scalar, Vec3 rhs);
Vec3 operator/(Vec3 lhs, double scalar);
Vec3 operator-(const Vec3& value);

double dot(const Vec3& lhs, const Vec3& rhs);
Vec3 cross(const Vec3& lhs, const Vec3& rhs);
double lengthSquared(const Vec3& value);
double length(const Vec3& value);
Vec3 normalized(const Vec3& value);
Color hadamard(const Color& lhs, const Color& rhs);
double luminance(const Color& color);
Color clampColor(const Color& color, double minValue, double maxValue);

std::ostream& operator<<(std::ostream& os, const Vec3& value);

}  // namespace pt
