#pragma once

#include "geometry/Primitive.h"

namespace rt {

/// A sphere: every point at distance `radius` from `center`.
class Sphere final : public Primitive {
public:
    Sphere(const Point3& center, double radius, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;

    const Point3& center() const { return center_; }
    double radius() const { return radius_; }

private:
    Point3 center_;
    double radius_;
    double radiusSquared_;
};

}  // namespace rt
