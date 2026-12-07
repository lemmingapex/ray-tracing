#pragma once
// Primitive: the interface every shape implements.
//
// A shape only has to answer three geometric questions:
//   1. Where (if anywhere) does a ray first hit me?     -> intersect()
//   2. Which way does my surface face at point p?       -> normalAt()
//   3. What box contains me? (for the BVH speed-up)     -> bounds()
// plus a utility, transformed(), that makes a moved/rotated/scaled copy.
// Everything else -- lighting, shadows, reflections -- is built on top of
// these answers and works for any shape.

#include <memory>
#include <optional>

#include "geometry/AABB.h"
#include "geometry/Material.h"
#include "geometry/Ray.h"
#include "math/Transform.h"

namespace rt {

class Primitive {
public:
    explicit Primitive(const Material& material) : material_(material) {}
    virtual ~Primitive() = default;

    /// The ray parameter t of the nearest intersection with tMin < t < tMax,
    /// or std::nullopt if the ray misses within that range.
    virtual std::optional<double> intersect(const Ray& ray, double tMin, double tMax) const = 0;

    /// Unit-length surface normal at a point p on the surface. The renderer
    /// flips it to face the incoming ray, so either side is acceptable here.
    virtual Vec3 normalAt(const Point3& p) const = 0;

    /// A box containing the whole shape. Unbounded shapes (planes) return
    /// an empty box and override isBounded().
    virtual AABB bounds() const = 0;
    virtual bool isBounded() const { return true; }

    /// Whether the shape encloses a volume, with an inside and an outside.
    /// Flat shapes (planes, triangles, disks, rectangles) don't: glass made
    /// of them is a thin sheet, like a window pane, and doesn't bend light.
    virtual bool isSolid() const { return true; }

    /// A copy of this shape moved, rotated and scaled by `t`.
    virtual std::unique_ptr<Primitive> transformed(const Similarity& t) const = 0;

    const Material& material() const { return material_; }

private:
    Material material_;
};

}  // namespace rt
