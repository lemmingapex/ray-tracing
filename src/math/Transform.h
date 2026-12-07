#pragma once
// Similarity: rotate, scale uniformly, then move. (Rotation and moving alone
// are called a "rigid motion"; adding uniform scaling makes a "similarity".)
//
//     X' = scale * (rotation * X) + translation
//
// Moving the camera, the lights and every object by the same similarity
// cannot change what the camera sees -- angles between directions are all
// preserved, and this renderer's lighting depends only on angles (lights do
// not fade with distance). The tests use that fact to check the whole
// renderer: transform a scene, render it, and compare with the original.

#include "math/Mat3.h"
#include "math/Vec3.h"

namespace rt {

struct Similarity {
    Mat3 rotation = Mat3::identity();  // must be a rotation (orthonormal, det +1)
    double scale = 1.0;                // must be positive
    Vec3 translation{0, 0, 0};

    /// Where a point ends up.
    Point3 point(const Point3& p) const { return scale * (rotation * p) + translation; }
    /// An offset between two points (e.g. a triangle edge): rotated and scaled, not moved.
    Vec3 vector(const Vec3& v) const { return scale * (rotation * v); }
    /// A pure direction (e.g. a normal): only rotated.
    Vec3 direction(const Vec3& d) const { return rotation * d; }
};

}  // namespace rt
