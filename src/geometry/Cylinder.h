#pragma once

#include "geometry/LocalFrame.h"
#include "geometry/Primitive.h"

namespace rt {

/// A solid round cylinder from `base` to `top` (the centers of its two flat
/// ends) with the given radius. The ends are closed with disks.
class Cylinder final : public Primitive {
public:
    Cylinder(const Point3& base, const Point3& top, double radius, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;

private:
    Cylinder(const LocalFrame& frame, double height, double radius, const Material& material);

    LocalFrame frame_;  // origin at the base, local z toward the top
    double height_;
    double radius_;
};

}  // namespace rt
