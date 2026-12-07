#include "accel/BVH.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace rt {

namespace {
constexpr std::uint32_t kMaxLeafSize = 4;
constexpr int kMaxStackDepth = 64;  // median splits halve the work: depth ~ log2(N)
constexpr double kInfinity = std::numeric_limits<double>::infinity();
}  // namespace

// Holds the temporary per-primitive data that is only needed while building.
struct BVHBuilder {
    struct Item {
        const Primitive* primitive;
        std::uint32_t index;  // position in the list given to the BVH
        AABB box;
        Point3 centroid;
    };

    BVH& bvh;
    std::vector<Item> items;

    std::uint32_t build(std::uint32_t begin, std::uint32_t end) {
        const auto nodeIndex = static_cast<std::uint32_t>(bvh.nodes_.size());
        bvh.nodes_.emplace_back();

        AABB box, centroidBox;
        for (std::uint32_t i = begin; i < end; ++i) {
            box.expand(items[i].box);
            centroidBox.expand(items[i].centroid);
        }
        bvh.nodes_[nodeIndex].box = box;

        const std::uint32_t count = end - begin;
        if (count <= kMaxLeafSize) {
            bvh.nodes_[nodeIndex].first = begin;
            bvh.nodes_[nodeIndex].count = static_cast<std::uint16_t>(count);
            return nodeIndex;
        }

        // Split at the median centroid along the axis where the centroids are
        // most spread out. nth_element is O(n): it places the median in the
        // middle with smaller items before it and larger ones after.
        const int axis = centroidBox.longestAxis();
        const std::uint32_t mid = begin + count / 2;
        std::nth_element(items.begin() + begin, items.begin() + mid, items.begin() + end,
                         [axis](const Item& a, const Item& b) { return a.centroid[axis] < b.centroid[axis]; });

        build(begin, mid);  // left child lands at nodeIndex + 1
        const std::uint32_t right = build(mid, end);

        // Note: nodes_ may have reallocated during the recursive calls, so
        // index it again rather than holding a reference across them.
        bvh.nodes_[nodeIndex].first = right;
        bvh.nodes_[nodeIndex].count = 0;
        bvh.nodes_[nodeIndex].axis = static_cast<std::uint8_t>(axis);
        return nodeIndex;
    }
};

BVH::BVH(std::vector<const Primitive*> primitives) {
    if (primitives.empty()) return;

    BVHBuilder builder{*this, {}};
    builder.items.reserve(primitives.size());
    for (std::size_t i = 0; i < primitives.size(); ++i) {
        const Primitive* p = primitives[i];
        if (!p->isBounded()) throw std::invalid_argument("BVH: unbounded primitive");
        const AABB b = p->bounds();
        builder.items.push_back({p, static_cast<std::uint32_t>(i), b, b.centroid()});
    }
    nodes_.reserve(2 * primitives.size());
    builder.build(0, static_cast<std::uint32_t>(builder.items.size()));

    primitives_.reserve(builder.items.size());
    indices_.reserve(builder.items.size());
    for (const auto& item : builder.items) {
        primitives_.push_back(item.primitive);
        indices_.push_back(item.index);
    }
}

bool BVH::closestHit(const Ray& ray, double tMin, double& tMax, const Primitive*& hitPrimitive,
                     std::uint32_t& hitIndex) const {
    if (nodes_.empty()) return false;

    const Vec3 invDir(1.0 / ray.direction.x, 1.0 / ray.direction.y, 1.0 / ray.direction.z);
    std::uint32_t stack[kMaxStackDepth];
    int top = 0;
    stack[top++] = 0;
    bool hit = false;

    while (top > 0) {
        const std::uint32_t index = stack[--top];
        const Node& node = nodes_[index];
        // tMax shrinks as hits are found, so boxes behind the current
        // nearest hit are skipped automatically. The box is tested a hair
        // (a billionth) farther than tMax: a shape's t and its box's t are
        // computed differently and can disagree in the last digits, and a
        // shape hit at the same t as the nearest so far must still be seen,
        // or the tie rule below could not apply.
        if (!node.box.hit(ray, invDir, tMin, tMax + 1e-9 * tMax)) continue;

        if (node.count > 0) {
            for (std::uint32_t i = node.first; i < node.first + node.count; ++i) {
                // Look just past tMax so a hit at exactly the same t (a ray
                // through an edge two triangles share) is seen and can be
                // settled by list position, not by the order of the tree.
                const auto t = primitives_[i]->intersect(ray, tMin, std::nextafter(tMax, kInfinity));
                if (t && (*t < tMax || (hit && indices_[i] < hitIndex))) {
                    tMax = *t;
                    hitPrimitive = primitives_[i];
                    hitIndex = indices_[i];
                    hit = true;
                }
            }
        } else {
            // Visit the child nearer the ray origin first (push it last), so
            // that tMax shrinks early and the far child is often skipped.
            const std::uint32_t left = index + 1, right = node.first;
            if (ray.direction[node.axis] < 0.0) {
                stack[top++] = left;
                stack[top++] = right;
            } else {
                stack[top++] = right;
                stack[top++] = left;
            }
        }
    }
    return hit;
}

bool BVH::anyHit(const Ray& ray, double tMin, double tMax) const {
    if (nodes_.empty()) return false;

    const Vec3 invDir(1.0 / ray.direction.x, 1.0 / ray.direction.y, 1.0 / ray.direction.z);
    std::uint32_t stack[kMaxStackDepth];
    int top = 0;
    stack[top++] = 0;

    while (top > 0) {
        const std::uint32_t index = stack[--top];
        const Node& node = nodes_[index];
        if (!node.box.hit(ray, invDir, tMin, tMax)) continue;

        if (node.count > 0) {
            for (std::uint32_t i = node.first; i < node.first + node.count; ++i) {
                if (primitives_[i]->intersect(ray, tMin, tMax)) return true;
            }
        } else {
            stack[top++] = node.first;
            stack[top++] = index + 1;
        }
    }
    return false;
}

int BVH::depth() const { return nodes_.empty() ? 0 : depthOf(0); }

int BVH::depthOf(std::uint32_t index) const {
    const Node& node = nodes_[index];
    if (node.count > 0) return 1;
    return 1 + std::max(depthOf(index + 1), depthOf(node.first));
}

}  // namespace rt
