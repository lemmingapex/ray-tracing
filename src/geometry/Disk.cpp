#include "geometry/Disk.h"

namespace rt {

Disk::Disk(const Point3& center, const Vec3& normal, double radius, const Material& material)
    : Disk(LocalFrame::alongZ(center, normal), radius, material) {}

Disk::Disk(const LocalFrame& frame, double radius, const Material& material)
    : Primitive(material), frame_(frame), radius_(radius) {}

std::optional<double> Disk::intersect(const Ray& worldRay, double tMin, double tMax) const {
    // In the disk's frame it lies in the plane z = 0 around the origin: hit
    // that plane as in Plane::intersect, then keep the hit only if it is
    // within the radius.
    const Ray ray = frame_.toLocal(worldRay);
    if (ray.direction.z == 0.0) return std::nullopt;  // parallel to the disk
    const double t = -ray.origin.z / ray.direction.z;
    if (t <= tMin || t >= tMax) return std::nullopt;
    const double x = ray.origin.x + t * ray.direction.x;
    const double y = ray.origin.y + t * ray.direction.y;
    if (x * x + y * y > radius_ * radius_) return std::nullopt;
    return t;
}

Vec3 Disk::normalAt(const Point3& /*p*/) const { return frame_.axis(2); }

std::unique_ptr<Primitive> Disk::transformed(const Similarity& t) const {
    return std::unique_ptr<Primitive>(new Disk(frame_.transformed(t), t.scale * radius_, material()));
}

AABB Disk::bounds() const { return frame_.boundsOf(Point3(-radius_, -radius_, 0.0), Point3(radius_, radius_, 0.0)); }

}  // namespace rt
