#pragma once
// Scene: everything that describes what to render.

#include <memory>
#include <optional>
#include <vector>

#include "accel/BVH.h"
#include "geometry/Primitive.h"
#include "scene/Camera.h"

namespace rt {

/// A point light: shines equally in all directions from one spot, with no
/// falloff over distance.
struct PointLight {
    Point3 position;
    double intensity = 1.0;
};

/// What a ray hit, and where along the ray.
struct Hit {
    double t;
    const Primitive* primitive;
};

class Scene {
public:
    int width = 0;   // image resolution in pixels
    int height = 0;
    Camera camera;
    std::vector<PointLight> lights;
    double ambientIntensity = 0.0;
    Color background{0, 0, 0};
    std::vector<std::unique_ptr<Primitive>> primitives;

    /// Call after adding primitives and before rendering. Builds the BVH
    /// unless useBVH is false, in which case every ray tests every primitive
    /// (slow, but handy for comparison and for checking the BVH).
    void prepare(bool useBVH = true);

    /// The nearest thing the ray hits with tMin < t < tMax.
    std::optional<Hit> closestHit(const Ray& ray, double tMin, double tMax) const;

    /// Whether the ray hits anything with tMin < t < tMax (shadow test).
    bool anyHit(const Ray& ray, double tMin, double tMax) const;

    /// A copy of the whole scene -- camera, lights and objects -- moved,
    /// rotated and scaled together. It renders the same image. Call
    /// prepare() on the copy before rendering it.
    Scene transformed(const Similarity& t) const;

    bool isPrepared() const { return prepared_; }
    const BVH& bvh() const { return bvh_; }

private:
    bool prepared_ = false;
    BVH bvh_;
    // Primitives the BVH does not hold: unbounded ones (planes), or all of
    // them when the BVH is disabled. These are tested one by one.
    std::vector<const Primitive*> unindexed_;
    // Each primitive's position in `primitives`, for settling exact ties:
    // for the BVH's primitives (in the order given to it) and for unindexed_.
    std::vector<std::size_t> indexedRank_, unindexedRank_;
};

}  // namespace rt
