#pragma once

#include "geometry/LocalFrame.h"
#include "geometry/Primitive.h"

namespace rt {

/// A capsule (a pill shape): every point within `radius` of the line
/// segment from `a` to `b`. It is a cylinder with a half-sphere on each end.
class Capsule final : public Primitive {
public:
    Capsule(const Point3& a, const Point3& b, double radius, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;

private:
    Capsule(const LocalFrame& frame, double length, double radius, const Material& material);

    LocalFrame frame_;  // origin at a, local z toward b
    double length_;     // distance from a to b
    double radius_;
};

}  // namespace rt
