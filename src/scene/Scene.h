#pragma once
// Scene: everything that describes what to render.

#include <memory>
#include <optional>
#include <vector>

#include "accel/BVH.h"
#include "geometry/Primitive.h"
#include "scene/Camera.h"

namespace rt {

/// A light: shines equally in all directions, with no falloff over
/// distance. With a radius of 0 it is a single point and casts hard-edged
/// shadows. With a radius it is a ball of light, and its shadows have soft
/// edges, because a point can see part of the ball and not the rest.
struct Light {
    Point3 position;
    double intensity = 1.0;
    double radius = 0.0;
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
    std::vector<Light> lights;
    double ambientIntensity = 0.0;
    Color background{0, 0, 0};
    // The image is gamma-encoded with this value as it is finished (see
    // Image::encodeGamma). 1 leaves the computed values as they are.
    double gamma = 1.0;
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
    /// Whether any primitive lets light through (set by prepare()). Shadow
    /// rays then have to look past the first thing they hit.
    bool hasTransparency() const { return hasTransparency_; }
    const BVH& bvh() const { return bvh_; }

private:
    bool prepared_ = false;
    bool hasTransparency_ = false;
    BVH bvh_;
    // Primitives the BVH does not hold: unbounded ones (planes), or all of
    // them when the BVH is disabled. These are tested one by one.
    std::vector<const Primitive*> unindexed_;
    // Each primitive's position in `primitives`, for settling exact ties:
    // for the BVH's primitives (in the order given to it) and for unindexed_.
    std::vector<std::size_t> indexedRank_, unindexedRank_;
};

}  // namespace rt
