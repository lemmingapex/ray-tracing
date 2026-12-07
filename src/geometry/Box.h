#pragma once

#include "geometry/LocalFrame.h"
#include "geometry/Primitive.h"

namespace rt {

/// A solid rectangular box: `size` wide along its own x axis, tall along y
/// and deep along z, centered on `center`, and turned by `rotationDegrees`
/// about x, then y, then z (see LocalFrame::rotated).
class Box final : public Primitive {
public:
    Box(const Point3& center, const Vec3& size, const Vec3& rotationDegrees, const Material& material);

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
