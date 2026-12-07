#pragma once
// BVH: Bounding Volume Hierarchy.
//
// The naive way to find what a ray hits is to test every primitive: O(N)
// per ray. A BVH is a binary tree of boxes. The root box holds everything;
// each node splits its primitives into two halves with their own (smaller)
// boxes, down to leaves holding a few primitives each. A ray that misses a
// box skips the whole subtree, so a typical ray tests O(log N) boxes and a
// handful of primitives.
//
// Construction here is deliberately simple: split at the median centroid
// along the box's longest axis. Production renderers use the "surface area
// heuristic" to choose better splits, but the median split already gives
// most of the speed-up.

#include <cstdint>
#include <vector>

#include "geometry/AABB.h"
#include "geometry/Primitive.h"

namespace rt {

class BVH {
public:
    BVH() = default;
    /// Builds a tree over `primitives` (all must be bounded). The BVH stores
    /// pointers only; the primitives must outlive it.
    explicit BVH(std::vector<const Primitive*> primitives);

    /// Nearest hit with tMin < t < tMax. On a hit, returns true, lowers
    /// tMax to the hit distance, and sets `hitPrimitive` and `hitIndex`, its
    /// position in the list the BVH was built from. When two primitives are
    /// hit at exactly the same t, the one earlier in that list wins, so the
    /// answer doesn't depend on the order the tree visits them in.
    bool closestHit(const Ray& ray, double tMin, double& tMax, const Primitive*& hitPrimitive,
                    std::uint32_t& hitIndex) const;

    /// True as soon as *any* hit with tMin < t < tMax is found. Shadow rays
    /// only need a yes/no answer, so they can stop early.
    bool anyHit(const Ray& ray, double tMin, double tMax) const;

    bool empty() const { return nodes_.empty(); }
    std::size_t nodeCount() const { return nodes_.size(); }
    int depth() const;

private:
    struct Node {
        AABB box;
        std::uint32_t first = 0;  // leaf: index of first primitive; inner: index of right child
        std::uint16_t count = 0;  // number of primitives; 0 means "inner node"
        std::uint8_t axis = 0;    // inner: the axis the children were split along
        // An inner node's left child always sits right after it in nodes_.
    };

    friend struct BVHBuilder;
    int depthOf(std::uint32_t node) const;

    std::vector<Node> nodes_;
    std::vector<const Primitive*> primitives_;
    std::vector<std::uint32_t> indices_;  // each primitive's position in the list given to the constructor
};

}  // namespace rt
