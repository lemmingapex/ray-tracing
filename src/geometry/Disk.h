#pragma once

#include "geometry/LocalFrame.h"
#include "geometry/Primitive.h"

namespace rt {

/// A flat, round disk: the points of the plane through `center`,
/// perpendicular to `normal`, that are within `radius` of the center.
class Disk final : public Primitive {
public:
    Disk(const Point3& center, const Vec3& normal, double radius, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;
    bool isSolid() const override { return false; }

private:
    Disk(const LocalFrame& frame, double radius, const Material& material);

    LocalFrame frame_;  // origin at the center, local z along the normal
    double radius_;
};

}  // namespace rt
