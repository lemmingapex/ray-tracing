#include "geometry/Sphere.h"

#include <cmath>

namespace rt {

Sphere::Sphere(const Point3& center, double radius, const Material& material)
    : Primitive(material), center_(center), radius_(radius), radiusSquared_(radius * radius) {}

std::optional<double> Sphere::intersect(const Ray& ray, double tMin, double tMax) const {
    // Sphere:  |P - C|^2 = r^2
    // Ray:     P = O + tD
    // Substitute and expand into a quadratic in t:
    //     (D.D) t^2 + 2 (D.(O-C)) t + ((O-C).(O-C) - r^2) = 0
    //       a           2*halfB            c
    // Using halfB instead of b cancels the 2s and 4s in the quadratic
    // formula:  t = (-halfB +/- sqrt(halfB^2 - a*c)) / a
    const Vec3 oc = ray.origin - center_;
    const double a = dot(ray.direction, ray.direction);
    const double halfB = dot(oc, ray.direction);
    const double c = dot(oc, oc) - radiusSquared_;
    const double discriminant = halfB * halfB - a * c;
    if (discriminant < 0.0) return std::nullopt;  // ray passes the sphere by

    // Try the nearer root first; if it is behind us (or out of range), the
    // ray may have started inside the sphere, so try the farther root.
    const double sqrtD = std::sqrt(discriminant);
    double t = (-halfB - sqrtD) / a;
    if (t <= tMin || t >= tMax) {
        t = (-halfB + sqrtD) / a;
        if (t <= tMin || t >= tMax) return std::nullopt;
    }
    return t;
}

Vec3 Sphere::normalAt(const Point3& p) const {
    // The normal points straight out from the center.
    return (p - center_) / radius_;
}

std::unique_ptr<Primitive> Sphere::transformed(const Similarity& t) const {
    return std::make_unique<Sphere>(t.point(center_), t.scale * radius_, material());
}

AABB Sphere::bounds() const {
    const Vec3 r(radius_);
    return {center_ - r, center_ + r};
}

}  // namespace rt
