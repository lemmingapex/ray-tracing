#include "geometry/Cone.h"

#include <cmath>

#include "math/Polynomial.h"

namespace rt {

Cone::Cone(const Point3& base, const Point3& apex, double radius, const Material& material)
    : Cone(LocalFrame::alongZ(base, apex - base), length(apex - base), radius, material) {}

Cone::Cone(const LocalFrame& frame, double height, double radius, const Material& material)
    : Primitive(material), frame_(frame), height_(height), radius_(radius), slope_(radius / height) {}

std::optional<double> Cone::intersect(const Ray& worldRay, double tMin, double tMax) const {
    const Ray ray = frame_.toLocal(worldRay);
    const Point3& o = ray.origin;
    const Vec3& d = ray.direction;
    double best = tMax;
    bool found = false;

    // The slanted side. At height z the cone's radius is k (h - z), so
    //     x^2 + y^2 = k^2 (h - z)^2,   0 <= z <= h.
    // That equation also describes a second, upside-down cone above the apex
    // (the two meet at the tip like an hourglass); the z range removes it.
    // Substituting the ray, with w = h - o.z:
    //     (dx^2 + dy^2 - k^2 dz^2) t^2 + 2 (ox dx + oy dy + k^2 w dz) t
    //         + (ox^2 + oy^2 - k^2 w^2) = 0
    // The t^2 coefficient is zero for rays parallel to the side; the solver
    // then falls back to the linear equation.
    const double k2 = slope_ * slope_;
    const double w = height_ - o.z;
    double roots[2];
    const int n = poly::solveQuadratic(d.x * d.x + d.y * d.y - k2 * d.z * d.z,
                                       2.0 * (o.x * d.x + o.y * d.y + k2 * w * d.z),
                                       o.x * o.x + o.y * o.y - k2 * w * w, roots);
    for (int i = 0; i < n; ++i) {
        const double t = roots[i];
        if (t <= tMin || t >= best) continue;
        const double z = o.z + t * d.z;
        if (z >= 0.0 && z <= height_) {
            best = t;
            found = true;
            break;
        }
    }

    // The base: the plane z = 0, cut to a disk of radius r.
    if (d.z != 0.0) {
        const double t = -o.z / d.z;
        if (t > tMin && t < best) {
            const double x = o.x + t * d.x;
            const double y = o.y + t * d.y;
            if (x * x + y * y <= radius_ * radius_) {
                best = t;
                found = true;
            }
        }
    }

    if (!found) return std::nullopt;
    return best;
}

Vec3 Cone::normalAt(const Point3& worldPoint) const {
    const Point3 p = frame_.pointToLocal(worldPoint);
    const double rho = std::sqrt(p.x * p.x + p.y * p.y);
    // Distance to the base plane, and to the slanted side. In the (rho, z)
    // half-plane the side is the line rho + k z - k h = 0.
    const double toBase = std::fabs(p.z);
    const double toSide = std::fabs(rho + slope_ * (p.z - height_)) / std::sqrt(1.0 + slope_ * slope_);
    if (toBase < toSide) return frame_.directionToWorld(Vec3(0, 0, -1));

    // The side's normal is the gradient of f = x^2 + y^2 - k^2 (h - z)^2,
    // which is (2x, 2y, 2 k^2 (h - z)). It vanishes at the very tip, where
    // no single direction is right; pointing along the axis is a fair answer.
    const Vec3 gradient(p.x, p.y, slope_ * slope_ * (height_ - p.z));
    if (lengthSquared(gradient) == 0.0) return frame_.directionToWorld(Vec3(0, 0, 1));
    return frame_.directionToWorld(normalize(gradient));
}

std::unique_ptr<Primitive> Cone::transformed(const Similarity& t) const {
    return std::unique_ptr<Primitive>(
        new Cone(frame_.transformed(t), t.scale * height_, t.scale * radius_, material()));
}

AABB Cone::bounds() const {
    return frame_.boundsOf(Point3(-radius_, -radius_, 0.0), Point3(radius_, radius_, height_));
}

}  // namespace rt
