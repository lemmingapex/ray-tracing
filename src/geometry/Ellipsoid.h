#pragma once

#include "geometry/Primitive.h"
#include "math/Mat3.h"

namespace rt {

/// An ellipsoid: a sphere stretched by different amounts along three axes,
/// then rotated.
///
/// `semiAxes` are the radii along the ellipsoid's own x, y and z axes.
/// The orientation R maps world space into the ellipsoid's own frame: a
/// world point X is on the surface when  R (X - center)  lies on the
/// axis-aligned ellipsoid.
class Ellipsoid final : public Primitive {
public:
    /// The scene-file form: R = RotX(theta) * RotY(phi). Two angles cannot
    /// describe every orientation; the constructor below can.
    Ellipsoid(const Point3& center, const Vec3& semiAxes, double thetaDegrees, double phiDegrees,
              const Material& material);

    /// Any orientation: `worldToLocal` must be a rotation matrix.
    Ellipsoid(const Point3& center, const Vec3& semiAxes, const Mat3& worldToLocal, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;

private:
    Point3 center_;
    Vec3 semiAxes_;
    Mat3 worldToLocal_;
    Mat3 quadric_;     // Q in (X-C)^T Q (X-C) = 1
    Vec3 halfExtent_;  // half the size of the world-space bounding box
};

}  // namespace rt
