#include "geometry/Cylinder.h"

#include <cmath>

#include "math/Polynomial.h"

namespace rt {

Cylinder::Cylinder(const Point3& base, const Point3& top, double radius, const Material& material)
    : Cylinder(LocalFrame::alongZ(base, top - base), length(top - base), radius, material) {}

Cylinder::Cylinder(const LocalFrame& frame, double height, double radius, const Material& material)
    : Primitive(material), frame_(frame), height_(height), radius_(radius) {}

std::optional<double> Cylinder::intersect(const Ray& worldRay, double tMin, double tMax) const {
    // In the cylinder's own frame it stands on the origin along z, so the
    // equations only involve x and y (for the curved side) or z (for the ends).
    const Ray ray = frame_.toLocal(worldRay);
    const Point3& o = ray.origin;
    const Vec3& d = ray.direction;
    double best = tMax;
    bool found = false;

    // The curved side: an infinite cylinder x^2 + y^2 = r^2, cut to 0 <= z <= h.
    // Substituting the ray gives a quadratic, exactly like a sphere but with
    // the z terms missing. (A ray along the axis has a = b = 0 and no roots.)
    double roots[2];
    const int n = poly::solveQuadratic(d.x * d.x + d.y * d.y,                   //
                                       2.0 * (o.x * d.x + o.y * d.y),           //
                                       o.x * o.x + o.y * o.y - radius_ * radius_, roots);
    for (int i = 0; i < n; ++i) {
        const double t = roots[i];
        if (t <= tMin || t >= best) continue;
        const double z = o.z + t * d.z;
        if (z >= 0.0 && z <= height_) {
            best = t;
            found = true;
            break;  // roots are sorted, so this is the nearest side hit
        }
    }

    // The two ends: planes z = 0 and z = h, cut to disks of radius r.
    if (d.z != 0.0) {
        for (const double capZ : {0.0, height_}) {
            const double t = (capZ - o.z) / d.z;
            if (t <= tMin || t >= best) continue;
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

Vec3 Cylinder::normalAt(const Point3& worldPoint) const {
    // p is on one of three surfaces. Pick the one it is closest to: the hit
    // point can be off by rounding error, so testing "exactly on" would fail.
    const Point3 p = frame_.pointToLocal(worldPoint);
    const double rho = std::sqrt(p.x * p.x + p.y * p.y);  // distance from the axis
    const double toSide = std::fabs(rho - radius_);
    const double toBottom = std::fabs(p.z);
    const double toTop = std::fabs(p.z - height_);
    Vec3 n;
    if (toBottom < toSide && toBottom <= toTop) {
        n = Vec3(0, 0, -1);
    } else if (toTop < toSide) {
        n = Vec3(0, 0, 1);
    } else {
        n = Vec3(p.x / rho, p.y / rho, 0.0);  // straight out from the axis
    }
    return frame_.directionToWorld(n);
}

std::unique_ptr<Primitive> Cylinder::transformed(const Similarity& t) const {
    return std::unique_ptr<Primitive>(
        new Cylinder(frame_.transformed(t), t.scale * height_, t.scale * radius_, material()));
}

AABB Cylinder::bounds() const {
    return frame_.boundsOf(Point3(-radius_, -radius_, 0.0), Point3(radius_, radius_, height_));
}

}  // namespace rt
