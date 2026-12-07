#include "geometry/Plane.h"

namespace rt {

Plane::Plane(const Point3& point, const Vec3& normal, const Material& material)
    : Primitive(material), point_(point), normal_(normalize(normal)) {}

std::optional<double> Plane::intersect(const Ray& ray, double tMin, double tMax) const {
    // Plane: (P - P0) . N = 0      Ray: P = O + tD
    // Substitute: (O + tD - P0) . N = 0   =>   t = (P0 - O) . N / (D . N)
    const double denom = dot(ray.direction, normal_);
    if (denom == 0.0) return std::nullopt;  // ray parallel to the plane
    const double t = dot(point_ - ray.origin, normal_) / denom;
    if (t <= tMin || t >= tMax) return std::nullopt;
    return t;
}

std::unique_ptr<Primitive> Plane::transformed(const Similarity& t) const {
    return std::make_unique<Plane>(t.point(point_), t.direction(normal_), material());
}

Vec3 Plane::normalAt(const Point3& /*p*/) const { return normal_; }

}  // namespace rt
