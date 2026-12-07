#pragma once

#include "geometry/LocalFrame.h"
#include "geometry/Primitive.h"

namespace rt {

/// A solid round cone: a disk of the given radius centered at `base`,
/// narrowing to a point at `apex`. The base is closed.
class Cone final : public Primitive {
public:
    Cone(const Point3& base, const Point3& apex, double radius, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;

private:
    Cone(const LocalFrame& frame, double height, double radius, const Material& material);

    LocalFrame frame_;  // origin at the base center, local z toward the apex
    double height_;
    double radius_;
    double slope_;      // k = radius / height: how fast the radius shrinks with z
};

}  // namespace rt
