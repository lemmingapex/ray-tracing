#pragma once

#include "geometry/LocalFrame.h"
#include "geometry/Primitive.h"

namespace rt {

/// A torus (doughnut): all points at distance `minorRadius` from a circle of
/// radius `majorRadius` around `center`. The circle lies in the plane
/// perpendicular to `axis`. Requires 0 < minorRadius < majorRadius.
class Torus final : public Primitive {
public:
    Torus(const Point3& center, const Vec3& axis, double majorRadius, double minorRadius, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;

private:
    Torus(const LocalFrame& frame, double majorRadius, double minorRadius, const Material& material);

    LocalFrame frame_;  // origin at the center, local z along the axis
    double major_;      // R: radius of the circle through the middle of the tube
    double minor_;      // r: radius of the tube
};

}  // namespace rt
