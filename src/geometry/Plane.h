#pragma once

#include "geometry/Primitive.h"

namespace rt {

/// An infinite plane through `point`, perpendicular to `normal`.
/// Handy as a floor or a back wall.
class Plane final : public Primitive {
public:
    Plane(const Point3& point, const Vec3& normal, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    bool isSolid() const override { return false; }
    AABB bounds() const override { return {}; }
    bool isBounded() const override { return false; }

private:
    Point3 point_;
    Vec3 normal_;
};

}  // namespace rt
