#pragma once

#include "geometry/Primitive.h"

namespace rt {

/// A flat triangle with corners v0, v1, v2.
class Triangle final : public Primitive {
public:
    Triangle(const Point3& v0, const Point3& v1, const Point3& v2, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    bool isSolid() const override { return false; }
    AABB bounds() const override;

private:
    Point3 v0_;
    Vec3 edge1_, edge2_;  // v1 - v0 and v2 - v0, precomputed once
    Vec3 normal_;         // unit normal, also precomputed
};

}  // namespace rt
