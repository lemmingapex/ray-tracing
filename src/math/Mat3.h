#pragma once
// Mat3: a minimal 3x3 matrix, just enough to turn shapes and scenes.

#include <cmath>

#include "math/Vec3.h"

namespace rt {

struct Mat3 {
    // Row-major: m[row][col].
    double m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

    static constexpr Mat3 identity() { return Mat3{}; }

    static constexpr Mat3 diagonal(double a, double b, double c) {
        Mat3 r;
        r.m[0][0] = a; r.m[1][1] = b; r.m[2][2] = c;
        return r;
    }

    /// Rotation by `radians` about the x axis.
    static Mat3 rotationX(double radians) {
        const double c = std::cos(radians), s = std::sin(radians);
        Mat3 r;
        r.m[1][1] = c; r.m[1][2] = -s;
        r.m[2][1] = s; r.m[2][2] = c;
        return r;
    }

    /// Rotation by `radians` about the y axis.
    static Mat3 rotationY(double radians) {
        const double c = std::cos(radians), s = std::sin(radians);
        Mat3 r;
        r.m[0][0] = c;  r.m[0][2] = s;
        r.m[2][0] = -s; r.m[2][2] = c;
        return r;
    }

    /// Rotation by `radians` about the z axis.
    static Mat3 rotationZ(double radians) {
        const double c = std::cos(radians), s = std::sin(radians);
        Mat3 r;
        r.m[0][0] = c; r.m[0][1] = -s;
        r.m[1][0] = s; r.m[1][1] = c;
        return r;
    }

    /// Rotation by `radians` about an arbitrary `axis` (Rodrigues' formula).
    static Mat3 rotation(const Vec3& axis, double radians) {
        const Vec3 k = normalize(axis);
        const double c = std::cos(radians), s = std::sin(radians), t = 1.0 - c;
        Mat3 r;
        r.m[0][0] = t * k.x * k.x + c;       r.m[0][1] = t * k.x * k.y - s * k.z; r.m[0][2] = t * k.x * k.z + s * k.y;
        r.m[1][0] = t * k.x * k.y + s * k.z; r.m[1][1] = t * k.y * k.y + c;       r.m[1][2] = t * k.y * k.z - s * k.x;
        r.m[2][0] = t * k.x * k.z - s * k.y; r.m[2][1] = t * k.y * k.z + s * k.x; r.m[2][2] = t * k.z * k.z + c;
        return r;
    }

    Mat3 transposed() const {
        Mat3 r;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j) r.m[i][j] = m[j][i];
        return r;
    }
};

inline Vec3 operator*(const Mat3& a, const Vec3& v) {
    return {a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z,
            a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z,
            a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z};
}

inline Mat3 operator*(const Mat3& a, const Mat3& b) {
    Mat3 r = Mat3::diagonal(0, 0, 0);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k) r.m[i][j] += a.m[i][k] * b.m[k][j];
    return r;
}

constexpr double kPi = 3.14159265358979323846;
constexpr double degreesToRadians(double degrees) { return degrees * kPi / 180.0; }

}  // namespace rt
