#pragma once

#include "geometry/LocalFrame.h"
#include "geometry/Primitive.h"

namespace rt {

/// A solid rectangular box. The scene file gives two opposite corners, so
/// boxes start out with edges along the world axes; transformed() can turn
/// them to any orientation.
class Box final : public Primitive {
public:
    Box(const Point3& corner1, const Point3& corner2, const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;

private:
    Box(const LocalFrame& frame, const Vec3& halfSize, const Material& material);

    LocalFrame frame_;  // origin at the center, local axes along the edges
    Vec3 halfSize_;     // the box is [-halfSize, +halfSize] in its own frame
};

}  // namespace rt
