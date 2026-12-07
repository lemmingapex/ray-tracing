#include "scene/Scene.h"

#include <cmath>
#include <limits>

namespace rt {

void Scene::prepare(bool useBVH) {
    std::vector<const Primitive*> indexed;
    unindexed_.clear();
    indexedRank_.clear();
    unindexedRank_.clear();
    hasTransparency_ = false;
    for (std::size_t i = 0; i < primitives.size(); ++i) {
        const Primitive* p = primitives[i].get();
        if (p->material().transparency > 0.0) hasTransparency_ = true;
        if (useBVH && p->isBounded()) {
            indexed.push_back(p);
            indexedRank_.push_back(i);
        } else {
            unindexed_.push_back(p);
            unindexedRank_.push_back(i);
        }
    }
    bvh_ = BVH(std::move(indexed));
    prepared_ = true;
}

Scene Scene::transformed(const Similarity& t) const {
    Scene out;
    out.width = width;
    out.height = height;
    out.camera = camera.transformed(t);
    for (const Light& light : lights) {
        out.lights.push_back({t.point(light.position), light.intensity, t.scale * light.radius});
    }
    out.ambientIntensity = ambientIntensity;
    out.background = background;
    out.gamma = gamma;
    for (const auto& p : primitives) out.primitives.push_back(p->transformed(t));
    return out;
}

std::optional<Hit> Scene::closestHit(const Ray& ray, double tMin, double tMax) const {
    // When two primitives are hit at exactly the same t, as when a ray passes
    // through an edge two triangles share, the one listed first in the scene
    // wins. Without a fixed rule the winner would depend on the order the
    // primitives happen to be tested in, and the BVH would change the image.
    const Primitive* nearest = nullptr;
    std::size_t nearestRank = 0;
    std::uint32_t bvhIndex = 0;
    if (bvh_.closestHit(ray, tMin, tMax, nearest, bvhIndex)) nearestRank = indexedRank_[bvhIndex];  // lowers tMax

    const double kInfinity = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < unindexed_.size(); ++i) {
        // Look just past tMax, so that a tie with the nearest hit is seen.
        const auto t = unindexed_[i]->intersect(ray, tMin, std::nextafter(tMax, kInfinity));
        if (t && (*t < tMax || (nearest && unindexedRank_[i] < nearestRank))) {
            tMax = *t;
            nearest = unindexed_[i];
            nearestRank = unindexedRank_[i];
        }
    }
    if (!nearest) return std::nullopt;
    return Hit{tMax, nearest};
}

bool Scene::anyHit(const Ray& ray, double tMin, double tMax) const {
    for (const Primitive* p : unindexed_) {
        if (p->intersect(ray, tMin, tMax)) return true;
    }
    return bvh_.anyHit(ray, tMin, tMax);
}

}  // namespace rt
