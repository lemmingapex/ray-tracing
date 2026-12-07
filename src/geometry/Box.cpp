#include "geometry/Box.h"

#include <cmath>
#include <utility>

namespace rt {

Box::Box(const Point3& corner1, const Point3& corner2, const Material& material)
    : Box(LocalFrame::at(0.5 * (corner1 + corner2)),
          Vec3(std::fabs(corner2.x - corner1.x), std::fabs(corner2.y - corner1.y), std::fabs(corner2.z - corner1.z)) *
              0.5,
          material) {}

Box::Box(const LocalFrame& frame, const Vec3& halfSize, const Material& material)
    : Primitive(material), frame_(frame), halfSize_(halfSize) {}

std::optional<double> Box::intersect(const Ray& worldRay, double tMin, double tMax) const {
    // The "slab" method, the same test the BVH uses on its bounding boxes.
    // A box is the overlap of three slabs (the space between two parallel
    // planes). Along the ray, each slab is one interval [tEnter, tExit]; the
    // ray is inside the box where all three intervals overlap.
    const Ray ray = frame_.toLocal(worldRay);
    double tNear = -INFINITY;
    double tFar = INFINITY;
    for (int axis = 0; axis < 3; ++axis) {
        const double o = ray.origin[axis];
        const double d = ray.direction[axis];
        const double e = halfSize_[axis];
        if (d == 0.0) {
            // Parallel to this slab: either always inside it or never.
            if (o < -e || o > e) return std::nullopt;
            continue;
        }
        double tEnter = (-e - o) / d;
        double tExit = (e - o) / d;
        if (tEnter > tExit) std::swap(tEnter, tExit);
        tNear = std::fmax(tNear, tEnter);
        tFar = std::fmin(tFar, tExit);
        if (tNear > tFar) return std::nullopt;  // the intervals don't overlap
    }
    // tNear is where the ray enters the box and tFar where it leaves. A ray
    // starting inside the box (a reflection inside a glass box, say) only
    // hits it on the way out.
    if (tNear > tMin && tNear < tMax) return tNear;
    if (tFar > tMin && tFar < tMax) return tFar;
    return std::nullopt;
}

Vec3 Box::normalAt(const Point3& worldPoint) const {
    // The face the point lies on is the one it is relatively farthest out
    // toward: compare each coordinate to the half-size on that axis.
    const Point3 p = frame_.pointToLocal(worldPoint);
    int face = 0;
    double farthest = -1.0;
    for (int axis = 0; axis < 3; ++axis) {
        const double reach = std::fabs(p[axis]) / halfSize_[axis];
        if (reach > farthest) {
            farthest = reach;
            face = axis;
        }
    }
    Vec3 n(0, 0, 0);
    n[face] = p[face] < 0.0 ? -1.0 : 1.0;
    return frame_.directionToWorld(n);
}

std::unique_ptr<Primitive> Box::transformed(const Similarity& t) const {
    return std::unique_ptr<Primitive>(new Box(frame_.transformed(t), t.scale * halfSize_, material()));
}

AABB Box::bounds() const { return frame_.boundsOf(-1.0 * halfSize_, halfSize_); }

}  // namespace rt
