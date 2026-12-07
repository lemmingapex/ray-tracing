#include <cmath>
#include <limits>
#include <memory>
#include <random>

#include "accel/BVH.h"
#include "geometry/Ellipsoid.h"
#include "geometry/Sphere.h"
#include "geometry/Triangle.h"
#include "scene/Scene.h"
#include "test.h"

using namespace rt;

namespace {

constexpr double kInf = std::numeric_limits<double>::infinity();

/// A random jumble of spheres, triangles and ellipsoids.
std::vector<std::unique_ptr<Primitive>> randomPrimitives(int count, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> pos(-10, 10), size(0.1, 1.5), angle(0, 360);
    auto randomPoint = [&] { return Point3(pos(rng), pos(rng), pos(rng)); };
    std::vector<std::unique_ptr<Primitive>> prims;
    for (int i = 0; i < count; ++i) {
        const Point3 c = randomPoint();
        switch (i % 3) {
            case 0: prims.push_back(std::make_unique<Sphere>(c, size(rng), Material{})); break;
            case 1: {
                const Vec3 e1(size(rng), size(rng), size(rng)), e2(-size(rng), size(rng), size(rng));
                prims.push_back(std::make_unique<Triangle>(c, c + e1, c + e2, Material{}));
                break;
            }
            default:
                prims.push_back(std::make_unique<Ellipsoid>(c, Vec3(size(rng), size(rng), size(rng)),
                                                            Vec3(angle(rng), angle(rng), angle(rng)), Material{}));
        }
    }
    return prims;
}

}  // namespace

TEST(bvh_empty) {
    const BVH bvh;
    double tMax = kInf;
    const Primitive* hit = nullptr;
    std::uint32_t index = 0;
    CHECK(!bvh.closestHit(Ray{Point3(0, 0, 0), Vec3(0, 0, 1)}, 0, tMax, hit, index));
    CHECK(!bvh.anyHit(Ray{Point3(0, 0, 0), Vec3(0, 0, 1)}, 0, kInf));
}

TEST(bvh_matches_brute_force) {
    // The BVH is purely an optimization: it must find exactly the same
    // nearest hit as testing every primitive.
    const auto prims = randomPrimitives(500, 1234);
    std::vector<const Primitive*> pointers;
    for (const auto& p : prims) pointers.push_back(p.get());
    const BVH bvh(pointers);
    CHECK(bvh.depth() < 20);

    std::mt19937 rng(99);
    std::uniform_real_distribution<double> pos(-15, 15), dir(-1, 1);
    int hits = 0;
    for (int i = 0; i < 5000; ++i) {
        const Ray ray{Point3(pos(rng), pos(rng), pos(rng)), normalize(Vec3(dir(rng), dir(rng), dir(rng)))};

        double bruteT = kInf;
        const Primitive* brute = nullptr;
        for (const Primitive* p : pointers) {
            if (auto t = p->intersect(ray, 1e-9, bruteT)) {
                bruteT = *t;
                brute = p;
            }
        }

        double bvhT = kInf;
        const Primitive* found = nullptr;
        std::uint32_t index = 0;
        const bool bvhHit = bvh.closestHit(ray, 1e-9, bvhT, found, index);
        CHECK_EQ(bvhHit, brute != nullptr);
        CHECK(found == brute);
        if (brute) {
            CHECK(pointers[index] == found);
            CHECK_EQ(bvhT, bruteT);
            ++hits;
        }
        CHECK_EQ(bvh.anyHit(ray, 1e-9, kInf), brute != nullptr);
        // anyHit must respect tMax: nothing is closer than the nearest hit.
        if (brute) CHECK(!bvh.anyHit(ray, 1e-9, bruteT * (1 - 1e-9)));
    }
    CHECK(hits > 500);  // make sure the test exercised a good number of hits
}

TEST(bvh_handles_coincident_primitives) {
    // Many primitives with the same centroid cannot be split spatially; the
    // median split must still terminate and work.
    std::vector<std::unique_ptr<Primitive>> prims;
    for (int i = 0; i < 100; ++i) prims.push_back(std::make_unique<Sphere>(Point3(0, 0, 0), 1.0 + i * 0.01, Material{}));
    std::vector<const Primitive*> pointers;
    for (const auto& p : prims) pointers.push_back(p.get());
    const BVH bvh(pointers);
    double t = kInf;
    const Primitive* hit = nullptr;
    std::uint32_t index = 0;
    CHECK(bvh.closestHit(Ray{Point3(0, 0, -10), Vec3(0, 0, 1)}, 0, t, hit, index));
    CHECK_NEAR(t, 10 - 1.99, 1e-9);  // the largest sphere is hit first
}

TEST(scene_with_and_without_bvh_agree) {
    Scene withBvh, without;
    for (auto& p : randomPrimitives(200, 7)) withBvh.primitives.push_back(std::move(p));
    for (auto& p : randomPrimitives(200, 7)) without.primitives.push_back(std::move(p));
    withBvh.prepare(true);
    without.prepare(false);
    CHECK(!withBvh.bvh().empty());
    CHECK(without.bvh().empty());

    std::mt19937 rng(5);
    std::uniform_real_distribution<double> pos(-15, 15), dir(-1, 1);
    for (int i = 0; i < 2000; ++i) {
        const Ray ray{Point3(pos(rng), pos(rng), pos(rng)), normalize(Vec3(dir(rng), dir(rng), dir(rng)))};
        const auto a = withBvh.closestHit(ray, 1e-9, kInf);
        const auto b = without.closestHit(ray, 1e-9, kInf);
        CHECK_EQ(a.has_value(), b.has_value());
        if (a && b) CHECK_EQ(a->t, b->t);
    }
}

TEST(exact_ties_go_to_the_primitive_listed_first) {
    // Copies of one triangle, slid along their own plane, are all hit at
    // t = 10, give or take rounding. Of those hit at the very nearest t, the
    // copy listed first in the scene must win whichever order they are
    // tested in, or the BVH would change the picture. Spheres around them
    // make the tree visit the copies in an order unlike the list.
    auto build = [](bool useBVH) {
        auto scene = std::make_unique<Scene>();
        for (auto& p : randomPrimitives(60, 3)) scene->primitives.push_back(std::move(p));
        for (int i = 0; i < 40; ++i) {
            const double x = (i % 8) * 0.3, y = (i / 8) * 0.3;
            scene->primitives.push_back(std::make_unique<Triangle>(Point3(x, y, 20), Point3(x + 4, y, 20),
                                                                   Point3(x, y + 4, 20), Material{}));
        }
        scene->prepare(useBVH);
        return scene;
    };
    const auto withBvh = build(true), without = build(false);

    int ties = 0;
    for (int i = 0; i < 400; ++i) {
        const Ray ray{Point3(0.5 + (i % 20) * 0.15, 0.5 + (i / 20) * 0.15, 30), Vec3(0, 0, -1)};
        const auto a = withBvh->closestHit(ray, 1e-9, kInf);
        const auto b = without->closestHit(ray, 1e-9, kInf);
        CHECK(a && b);
        if (!a || !b) continue;
        CHECK_EQ(a->t, b->t);
        // Same position in the scene, not just the same t.
        std::size_t ia = 0, ib = 0;
        for (std::size_t k = 0; k < withBvh->primitives.size(); ++k) {
            if (withBvh->primitives[k].get() == a->primitive) ia = k;
            if (without->primitives[k].get() == b->primitive) ib = k;
        }
        CHECK_EQ(ia, ib);
        if (ia >= 60) ++ties;
    }
    CHECK(ties > 100);  // most rays pass through several copies
}
