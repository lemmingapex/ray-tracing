#pragma once
// LocalFrame: a shape's own coordinate system.
//
// A torus is easiest to describe lying flat around the z axis, centered at
// the origin; a cylinder standing on the origin along z; a box or an
// ellipsoid centered on the origin with its axes along x, y and z. Rather
// than solving for each shape in an arbitrary position and orientation, we
// move the *ray* into the shape's frame, solve the easy problem there, and
// rotate the answer (the normal) back. This is called working in "object
// space".
//
// A frame can be made two ways:
//   - alongZ(origin, axis), for round shapes, which only need an axis;
//   - rotated(origin, angles), for shapes that need a full orientation:
//     the shape is turned about x, then about y, then about z.
//
// The frame is a rotation plus an origin, so lengths are unchanged: a ray's
// t is the same in both frames, and no conversion is needed for distances.

#include "geometry/AABB.h"
#include "geometry/Ray.h"
#include "math/Mat3.h"
#include "math/Transform.h"

namespace rt {

class LocalFrame {
public:
    LocalFrame() = default;

    /// A frame at `origin` whose local z axis points along `axis` (any
    /// length but zero). The local x and y axes are chosen arbitrarily,
    /// which is fine for shapes that are round about z.
    static LocalFrame alongZ(const Point3& origin, const Vec3& axis);

    /// A frame at `origin` whose axes match the world's.
    static LocalFrame at(const Point3& origin) { return {origin, Mat3::identity()}; }

    /// A frame at `origin` turned by `degrees.x` about the x axis, then by
    /// `degrees.y` about the y axis, then by `degrees.z` about the z axis.
    /// The turns are about the world's fixed axes, in that order.
    static LocalFrame rotated(const Point3& origin, const Vec3& degrees);

    Ray toLocal(const Ray& ray) const {
        return {worldToLocal_ * (ray.origin - origin_), worldToLocal_ * ray.direction};
    }
    Point3 pointToLocal(const Point3& p) const { return worldToLocal_ * (p - origin_); }
    Vec3 directionToWorld(const Vec3& d) const { return localToWorld_ * d; }
    Point3 pointToWorld(const Point3& p) const { return origin_ + localToWorld_ * p; }

    const Point3& origin() const { return origin_; }
    /// The frame's x (0), y (1) or z (2) axis, as a unit vector in world space.
    Vec3 axis(int i) const { return {localToWorld_.m[0][i], localToWorld_.m[1][i], localToWorld_.m[2][i]}; }

    /// World-space bounding box of the local box [lo, hi].
    AABB boundsOf(const Point3& lo, const Point3& hi) const;

    /// The frame after moving the whole scene by `t`. Scaling is not part of
    /// a frame: shapes scale their own dimensions.
    LocalFrame transformed(const Similarity& t) const;

private:
    LocalFrame(const Point3& origin, const Mat3& worldToLocal)
        : origin_(origin), worldToLocal_(worldToLocal), localToWorld_(worldToLocal.transposed()) {}

    Point3 origin_{0, 0, 0};
    Mat3 worldToLocal_ = Mat3::identity();
    Mat3 localToWorld_ = Mat3::identity();  // the inverse of a rotation is its transpose
};

inline LocalFrame LocalFrame::alongZ(const Point3& origin, const Vec3& axis) {
    // Build two unit vectors perpendicular to the axis and to each other.
    // Crossing with any vector not parallel to the axis gives the first.
    const Vec3 w = normalize(axis);
    const Vec3 helper = std::fabs(w.x) < 0.9 ? Vec3(1, 0, 0) : Vec3(0, 1, 0);
    const Vec3 u = normalize(cross(helper, w));
    const Vec3 v = cross(w, u);
    // The rows of a world-to-local rotation are the local axes in world space.
    Mat3 m;
    for (int j = 0; j < 3; ++j) {
        m.m[0][j] = u[j];
        m.m[1][j] = v[j];
        m.m[2][j] = w[j];
    }
    return {origin, m};
}

inline LocalFrame LocalFrame::rotated(const Point3& origin, const Vec3& degrees) {
    // Turning about x first, then y, then z is the product Rz * Ry * Rx (the
    // rightmost matrix acts first). That maps local to world; the inverse,
    // world to local, is its transpose.
    const Mat3 localToWorld = Mat3::rotationZ(degreesToRadians(degrees.z)) *
                              Mat3::rotationY(degreesToRadians(degrees.y)) *
                              Mat3::rotationX(degreesToRadians(degrees.x));
    return {origin, localToWorld.transposed()};
}

inline AABB LocalFrame::boundsOf(const Point3& lo, const Point3& hi) const {
    AABB box;
    for (int corner = 0; corner < 8; ++corner) {
        const Point3 p((corner & 1) ? hi.x : lo.x, (corner & 2) ? hi.y : lo.y, (corner & 4) ? hi.z : lo.z);
        box.expand(pointToWorld(p));
    }
    return box;
}

inline LocalFrame LocalFrame::transformed(const Similarity& t) const {
    // A world point X' = s*M*X + T came from X = M^T (X' - T) / s, so the new
    // frame has origin t.point(origin) and world-to-local rotation R * M^T.
    return {t.point(origin_), worldToLocal_ * t.rotation.transposed()};
}

}  // namespace rt
