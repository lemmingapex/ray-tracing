#include "geometry/Capsule.h"

#include <algorithm>
#include <cmath>

#include "math/Polynomial.h"

namespace rt {

Capsule::Capsule(const Point3& a, const Point3& b, double radius, const Material& material)
    : Capsule(LocalFrame::alongZ(a, b - a), length(b - a), radius, material) {}

Capsule::Capsule(const LocalFrame& frame, double length, double radius, const Material& material)
    : Primitive(material), frame_(frame), length_(length), radius_(radius) {}

std::optional<double> Capsule::intersect(const Ray& worldRay, double tMin, double tMax) const {
    // In the capsule's frame its segment runs from the origin up the z axis
    // to z = L. The surface has three parts, and each is only valid in its
    // own range of z:
    //   - the side of a cylinder of radius r, for 0 <= z <= L;
    //   - a sphere of radius r around the origin, for z <= 0;
    //   - a sphere of radius r around (0, 0, L), for z >= L.
    // The rest of each sphere lies inside the cylinder, so a hit there is
    // not on the surface. The nearest valid hit of the three is the answer,
    // whether the ray starts outside or (for glass) inside.
    const Ray ray = frame_.toLocal(worldRay);
    const Point3& o = ray.origin;
    const Vec3& d = ray.direction;
    double best = tMax;
    bool found = false;
    auto consider = [&](const double* roots, int count, double zLow, double zHigh) {
        for (int i = 0; i < count; ++i) {
            const double t = roots[i];
            if (t <= tMin || t >= best) continue;
            const double z = o.z + t * d.z;
            if (z >= zLow && z <= zHigh) {
                best = t;
                found = true;
                return;  // roots are sorted, so this is the nearest valid one
            }
        }
    };

    const double r2 = radius_ * radius_;
    double roots[2];
    // The side, as in Cylinder::intersect.
    int n = poly::solveQuadratic(d.x * d.x + d.y * d.y, 2.0 * (o.x * d.x + o.y * d.y), o.x * o.x + o.y * o.y - r2,
                                 roots);
    consider(roots, n, 0.0, length_);
    // The two ends, as in Sphere::intersect.
    for (const double endZ : {0.0, length_}) {
        const Vec3 oc(o.x, o.y, o.z - endZ);
        n = poly::solveQuadratic(dot(d, d), 2.0 * dot(oc, d), dot(oc, oc) - r2, roots);
        if (endZ == 0.0) {
            consider(roots, n, -radius_, 0.0);
        } else {
            consider(roots, n, length_, length_ + radius_);
        }
    }
    if (!found) return std::nullopt;
    return best;
}

Vec3 Capsule::normalAt(const Point3& worldPoint) const {
    // The normal points away from the nearest point of the segment, which is
    // the point's own height z, kept between 0 and L.
    const Point3 p = frame_.pointToLocal(worldPoint);
    const Point3 nearest(0.0, 0.0, std::clamp(p.z, 0.0, length_));
    return frame_.directionToWorld(normalize(p - nearest));
}

std::unique_ptr<Primitive> Capsule::transformed(const Similarity& t) const {
    return std::unique_ptr<Primitive>(
        new Capsule(frame_.transformed(t), t.scale * length_, t.scale * radius_, material()));
}

AABB Capsule::bounds() const {
    return frame_.boundsOf(Point3(-radius_, -radius_, -radius_), Point3(radius_, radius_, length_ + radius_));
}

}  // namespace rt
