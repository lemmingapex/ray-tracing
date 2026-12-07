#pragma once
// Vec3: the one math type a ray tracer cannot live without.
//
// The same three-number struct is used for three different ideas:
//   * a point in space        (Point3)
//   * a direction / offset    (Vec3)
//   * an RGB color            (Color, each channel nominally 0..1)
// Keeping them as one type keeps the code short; the aliases below exist
// only to make function signatures say what they mean.
//
// Everything is inline and in doubles. Doubles avoid most precision trouble
// (shadow acne, cracks between triangles) and inlining lets the compiler
// turn the vector math into a handful of instructions.

#include <cmath>
#include <ostream>

namespace rt {

struct Vec3 {
    double x = 0.0, y = 0.0, z = 0.0;

    constexpr Vec3() = default;
    constexpr Vec3(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}
    /// A vector with all three components set to s, e.g. Vec3(1) is white.
    constexpr explicit Vec3(double s) : x(s), y(s), z(s) {}

    constexpr double operator[](int i) const { return i == 0 ? x : (i == 1 ? y : z); }
    double& operator[](int i) { return i == 0 ? x : (i == 1 ? y : z); }

    constexpr Vec3 operator-() const { return {-x, -y, -z}; }

    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3& operator*=(double s) { x *= s; y *= s; z *= s; return *this; }
    Vec3& operator/=(double s) { return *this *= (1.0 / s); }
};

using Point3 = Vec3;
using Color = Vec3;

constexpr Vec3 operator+(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
constexpr Vec3 operator-(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
constexpr Vec3 operator*(const Vec3& a, double s) { return {a.x * s, a.y * s, a.z * s}; }
constexpr Vec3 operator*(double s, const Vec3& a) { return a * s; }
constexpr Vec3 operator/(const Vec3& a, double s) { return a * (1.0 / s); }

/// Component-wise product. For colors this is "filtering": a red surface
/// (1,0,0) lit by white light (1,1,1) reflects (1,0,0).
constexpr Vec3 operator*(const Vec3& a, const Vec3& b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }

/// Dot product: |a||b|cos(angle). Zero when perpendicular, positive when the
/// vectors point the same general way. Used everywhere in shading.
constexpr double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/// Cross product: a vector perpendicular to both a and b (right-hand rule),
/// with length equal to the area of the parallelogram they span.
constexpr Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

constexpr double lengthSquared(const Vec3& v) { return dot(v, v); }
inline double length(const Vec3& v) { return std::sqrt(lengthSquared(v)); }

/// Unit vector in the direction of v. (v must not be the zero vector.)
inline Vec3 normalize(const Vec3& v) { return v / length(v); }

/// Mirror direction d about the surface normal n (n must be unit length):
///   r = d - 2 (d . n) n
constexpr Vec3 reflect(const Vec3& d, const Vec3& n) { return d - 2.0 * dot(d, n) * n; }

inline Vec3 min(const Vec3& a, const Vec3& b) {
    return {std::fmin(a.x, b.x), std::fmin(a.y, b.y), std::fmin(a.z, b.z)};
}
inline Vec3 max(const Vec3& a, const Vec3& b) {
    return {std::fmax(a.x, b.x), std::fmax(a.y, b.y), std::fmax(a.z, b.z)};
}

inline bool isFinite(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

inline std::ostream& operator<<(std::ostream& os, const Vec3& v) {
    return os << '(' << v.x << ", " << v.y << ", " << v.z << ')';
}

}  // namespace rt
