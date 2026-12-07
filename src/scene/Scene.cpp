#include "scene/Scene.h"

namespace rt {

void Scene::prepare(bool useBVH) {
    std::vector<const Primitive*> indexed;
    unindexed_.clear();
    for (const auto& p : primitives) {
        if (useBVH && p->isBounded()) {
            indexed.push_back(p.get());
        } else {
            unindexed_.push_back(p.get());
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
    for (const PointLight& light : lights) out.lights.push_back({t.point(light.position), light.intensity});
    out.ambientIntensity = ambientIntensity;
    out.background = background;
    for (const auto& p : primitives) out.primitives.push_back(p->transformed(t));
    return out;
}

std::optional<Hit> Scene::closestHit(const Ray& ray, double tMin, double tMax) const {
    const Primitive* nearest = nullptr;
    bvh_.closestHit(ray, tMin, tMax, nearest);  // lowers tMax on a hit
    for (const Primitive* p : unindexed_) {
        if (auto t = p->intersect(ray, tMin, tMax)) {
            tMax = *t;
            nearest = p;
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
