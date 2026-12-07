#pragma once
// AABB: an axis-aligned bounding box.
//
// Boxes are cheap to test against a ray, so we wrap groups of primitives in
// boxes: if a ray misses the box, it misses everything inside. See accel/BVH.h.

#include <algorithm>
#include <limits>

#include "geometry/Ray.h"
#include "math/Vec3.h"

namespace rt {

struct AABB {
    static constexpr double kInf = std::numeric_limits<double>::infinity();

    // An "empty" box: expanding it by any point yields a box around that point.
    Point3 lo{kInf, kInf, kInf};
    Point3 hi{-kInf, -kInf, -kInf};

    AABB() = default;
    AABB(const Point3& a, const Point3& b) : lo(min(a, b)), hi(max(a, b)) {}

    void expand(const Point3& p) { lo = min(lo, p); hi = max(hi, p); }
    void expand(const AABB& b) { lo = min(lo, b.lo); hi = max(hi, b.hi); }

    Point3 centroid() const { return 0.5 * (lo + hi); }
    Vec3 extent() const { return hi - lo; }

    int longestAxis() const {
        const Vec3 e = extent();
        if (e.x >= e.y && e.x >= e.z) return 0;
        return e.y >= e.z ? 1 : 2;
    }

    /// The "slab" test. Between the planes x = lo.x and x = hi.x the ray
    /// occupies some t-interval; likewise for y and z. The ray hits the box
    /// iff the three intervals overlap. `invDir` is 1/direction, precomputed
    /// once per ray (division is slow; infinities for zero components work
    /// out correctly under IEEE arithmetic).
    bool hit(const Ray& ray, const Vec3& invDir, double tMin, double tMax) const {
        for (int axis = 0; axis < 3; ++axis) {
            double t0 = (lo[axis] - ray.origin[axis]) * invDir[axis];
            double t1 = (hi[axis] - ray.origin[axis]) * invDir[axis];
            if (invDir[axis] < 0.0) std::swap(t0, t1);
            // Written so that a NaN (0 * inf) leaves the interval unchanged.
            tMin = t0 > tMin ? t0 : tMin;
            tMax = t1 < tMax ? t1 : tMax;
            if (tMax < tMin) return false;
        }
        return true;
    }
};

}  // namespace rt
