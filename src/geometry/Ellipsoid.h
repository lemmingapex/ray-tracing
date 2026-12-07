#pragma once

#include "geometry/LocalFrame.h"
#include "geometry/Primitive.h"

namespace rt {

/// An ellipsoid: a sphere stretched by different amounts along three axes,
/// then turned.
///
/// `radii` are the semi-axes, the distances from the center to the surface
/// along the ellipsoid's own x, y and z axes. `rotationDegrees` turns it
/// about x, then y, then z (see LocalFrame::rotated).
class Ellipsoid final : public Primitive {
public:
    Ellipsoid(const Point3& center, const Vec3& radii, const Vec3& rotationDegrees, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;

private:
    Ellipsoid(const LocalFrame& frame, const Vec3& radii, const Material& material);

    LocalFrame frame_;  // origin at the center, local axes along the ellipsoid's axes
    Vec3 radii_;        // semi-axes a, b, c
    Vec3 inverseRadii_; // 1/a, 1/b, 1/c: shrinks the ellipsoid to a unit sphere
};

}  // namespace rt
