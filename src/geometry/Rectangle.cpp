#include "geometry/Rectangle.h"

#include <cmath>

namespace rt {

Rectangle::Rectangle(const Point3& center, double width, double depth, const Vec3& rotationDegrees,
                     const Material& material)
    : Rectangle(LocalFrame::rotated(center, rotationDegrees), 0.5 * width, 0.5 * depth, material) {}

Rectangle::Rectangle(const LocalFrame& frame, double halfWidth, double halfDepth, const Material& material)
    : Primitive(material), frame_(frame), halfWidth_(halfWidth), halfDepth_(halfDepth) {}

std::optional<double> Rectangle::intersect(const Ray& worldRay, double tMin, double tMax) const {
    // In the rectangle's frame it lies in the plane y = 0: hit that plane,
    // then keep the hit only if it is within the edges.
    const Ray ray = frame_.toLocal(worldRay);
    if (ray.direction.y == 0.0) return std::nullopt;  // parallel to the rectangle
    const double t = -ray.origin.y / ray.direction.y;
    if (t <= tMin || t >= tMax) return std::nullopt;
    const double x = ray.origin.x + t * ray.direction.x;
    const double z = ray.origin.z + t * ray.direction.z;
    if (std::fabs(x) > halfWidth_ || std::fabs(z) > halfDepth_) return std::nullopt;
    return t;
}

Vec3 Rectangle::normalAt(const Point3& /*p*/) const { return frame_.axis(1); }

std::unique_ptr<Primitive> Rectangle::transformed(const Similarity& t) const {
    return std::unique_ptr<Primitive>(
        new Rectangle(frame_.transformed(t), t.scale * halfWidth_, t.scale * halfDepth_, material()));
}

AABB Rectangle::bounds() const {
    return frame_.boundsOf(Point3(-halfWidth_, 0.0, -halfDepth_), Point3(halfWidth_, 0.0, halfDepth_));
}

}  // namespace rt
