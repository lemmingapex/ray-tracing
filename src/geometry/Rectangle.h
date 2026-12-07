#pragma once

#include "geometry/LocalFrame.h"
#include "geometry/Primitive.h"

namespace rt {

/// A flat rectangle, `width` along its own x axis and `depth` along its own
/// z axis, centered on `center`. Unturned, it lies flat like a floor tile,
/// facing up (+y). `rotationDegrees` turns it about x, then y, then z (see
/// LocalFrame::rotated): 90 degrees about x stands it up as a wall facing +z.
class Rectangle final : public Primitive {
public:
    Rectangle(const Point3& center, double width, double depth, const Vec3& rotationDegrees,
              const Material& material);

    std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const override;
    Vec3 normalAt(const Point3& p) const override;
    std::unique_ptr<Primitive> transformed(const Similarity& t) const override;
    AABB bounds() const override;
    bool isSolid() const override { return false; }

private:
    Rectangle(const LocalFrame& frame, double halfWidth, double halfDepth, const Material& material);

    LocalFrame frame_;  // origin at the center, local y along the normal
    double halfWidth_;
    double halfDepth_;
};

}  // namespace rt
