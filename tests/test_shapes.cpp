// Tests for the shapes that are solved in their own local frame: torus,
// cylinder, cone, box, disk, rectangle and capsule. (Ellipsoids are in
// test_primitives.cpp, next to the sphere they are compared with.)

#include <cmath>
#include <limits>
#include <memory>
#include <random>
#include <vector>

#include "geometry/Box.h"
#include "geometry/Capsule.h"
#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/Disk.h"
#include "geometry/Ellipsoid.h"
#include "geometry/LocalFrame.h"
#include "geometry/Rectangle.h"
#include "geometry/Sphere.h"
#include "geometry/Torus.h"
#include "math/Mat3.h"
#include "test.h"

using namespace rt;

namespace {
constexpr double kInf = std::numeric_limits<double>::infinity();
const Material kMat{};

/// Distance from p to the surface of a torus centered at the origin around
/// the z axis: how far p is from the center circle, minus the tube radius.
double torusSurfaceError(const Point3& p, double major, double minor) {
    const double rho = std::sqrt(p.x * p.x + p.y * p.y);
    return std::hypot(rho - major, p.z) - minor;
}
}  // namespace

// ---- Torus ----------------------------------------------------------------

TEST(torus_hit_through_the_tube) {
    // Ring of radius 2 around the z axis, tube radius 0.5. A ray along the x
    // axis crosses the tube four times: x = -2.5, -1.5, 1.5, 2.5.
    const Torus torus(Point3(0, 0, 0), Vec3(0, 0, 1), 2.0, 0.5, kMat);
    const Ray ray{Point3(-5, 0, 0), Vec3(1, 0, 0)};
    const auto first = torus.intersect(ray, 0, kInf);
    CHECK(first.has_value());
    if (first) CHECK_NEAR(*first, 2.5, 1e-9);
    // Raising tMin past the first hit finds the next ones.
    const auto second = torus.intersect(ray, 3.0, kInf);
    CHECK(second.has_value());
    if (second) CHECK_NEAR(*second, 3.5, 1e-9);
    const auto fourth = torus.intersect(ray, 7.0, kInf);
    CHECK(fourth.has_value());
    if (fourth) CHECK_NEAR(*fourth, 7.5, 1e-9);
}

TEST(torus_ray_through_the_hole_misses) {
    const Torus torus(Point3(0, 0, 0), Vec3(0, 0, 1), 2.0, 0.5, kMat);
    CHECK(!torus.intersect(Ray{Point3(0, 0, -5), Vec3(0, 0, 1)}, 0, kInf));
    CHECK(!torus.intersect(Ray{Point3(1.4, 0, -5), Vec3(0, 0, 1)}, 0, kInf));  // just inside the hole
    CHECK(!torus.intersect(Ray{Point3(-5, 0, 0.6), Vec3(1, 0, 0)}, 0, kInf));  // just above
    CHECK(!torus.intersect(Ray{Point3(-5, 0, 0), Vec3(-1, 0, 0)}, 0, kInf));   // pointing away
}

TEST(torus_normals) {
    const Torus torus(Point3(0, 0, 0), Vec3(0, 0, 1), 2.0, 0.5, kMat);
    CHECK_VEC_NEAR(torus.normalAt(Point3(2.5, 0, 0)), Vec3(1, 0, 0), 1e-12);    // outer edge
    CHECK_VEC_NEAR(torus.normalAt(Point3(0, 1.5, 0)), Vec3(0, -1, 0), 1e-12);   // inner edge faces the hole
    CHECK_VEC_NEAR(torus.normalAt(Point3(0, -2, 0.5)), Vec3(0, 0, 1), 1e-12);  // top of the tube
    const auto t = torus.intersect(Ray{Point3(2, 0, 5), Vec3(0, 0, -1)}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 4.5, 1e-9);
}

TEST(torus_direction_need_not_be_unit_length) {
    const Torus torus(Point3(0, 0, 0), Vec3(0, 0, 1), 2.0, 0.5, kMat);
    const auto t = torus.intersect(Ray{Point3(-5, 0, 0), Vec3(4, 0, 0)}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 2.5 / 4.0, 1e-9);
}

TEST(torus_hits_land_on_the_surface) {
    // A quartic is solved with much less margin than a quadratic, so check
    // that hit points really are on the surface, including from far away
    // and for grazing rays.
    const double R = 3.0, r = 1.0;
    const Torus torus(Point3(0, 0, 0), Vec3(0, 0, 1), R, r, kMat);
    std::mt19937 rng(7);
    std::uniform_real_distribution<double> unit(-1.0, 1.0);
    int hits = 0;
    for (int i = 0; i < 2000; ++i) {
        const Vec3 from = normalize(Vec3(unit(rng), unit(rng), unit(rng)));
        const double distance = (i % 2 == 0) ? 10.0 : 1000.0;
        const Point3 origin = distance * from;
        const Point3 target(4.0 * unit(rng), 4.0 * unit(rng), 1.2 * unit(rng));
        const Ray ray{origin, normalize(target - origin)};
        if (const auto t = torus.intersect(ray, 0, kInf)) {
            ++hits;
            CHECK_NEAR(torusSurfaceError(ray.at(*t), R, r), 0.0, 1e-7);
        }
    }
    CHECK(hits > 500);
}

TEST(torus_works_at_any_size) {
    // The quartic's coefficients grow with the fourth power of the size, so
    // a solver tuned for one size can quietly lose roots at another. The
    // same torus and rays, scaled together, must give proportional answers.
    std::mt19937 rng(3);
    std::uniform_real_distribution<double> unit(-1.0, 1.0);
    const Vec3 axis(0.3, 1.0, -0.2);
    const Torus reference(Point3(0, 0, 0), axis, 1.0, 0.35, kMat);
    for (int i = 0; i < 300; ++i) {
        const Point3 origin = 4.0 * normalize(Vec3(unit(rng), unit(rng), unit(rng)));
        const Vec3 d = normalize(Point3(1.4 * unit(rng), 1.4 * unit(rng), 1.4 * unit(rng)) - origin);
        const auto expected = reference.intersect(Ray{origin, d}, 0, kInf);
        for (const double size : {1e-3, 1e3}) {
            const Torus scaled(Point3(0, 0, 0), axis, size, 0.35 * size, kMat);
            const auto t = scaled.intersect(Ray{size * origin, d}, 0, kInf);
            CHECK_EQ(t.has_value(), expected.has_value());
            if (t && expected) CHECK_NEAR(*t / size, *expected, 1e-9);
        }
    }
}

// ---- Cylinder -------------------------------------------------------------

TEST(cylinder_side_and_caps) {
    const Cylinder cyl(Point3(0, 0, 0), Point3(0, 0, 2), 1.0, kMat);
    const Ray side{Point3(-5, 0, 1), Vec3(1, 0, 0)};
    const auto t = cyl.intersect(side, 0, kInf);
    CHECK(t.has_value());
    if (t) {
        CHECK_NEAR(*t, 4.0, 1e-12);
        CHECK_VEC_NEAR(cyl.normalAt(side.at(*t)), Vec3(-1, 0, 0), 1e-12);
    }
    const Ray down{Point3(0.3, 0.2, 5), Vec3(0, 0, -1)};
    const auto top = cyl.intersect(down, 0, kInf);
    CHECK(top.has_value());
    if (top) {
        CHECK_NEAR(*top, 3.0, 1e-12);
        CHECK_VEC_NEAR(cyl.normalAt(down.at(*top)), Vec3(0, 0, 1), 1e-12);
    }
    const Ray up{Point3(-0.5, 0, -3), Vec3(0, 0, 1)};
    const auto bottom = cyl.intersect(up, 0, kInf);
    CHECK(bottom.has_value());
    if (bottom) {
        CHECK_NEAR(*bottom, 3.0, 1e-12);
        CHECK_VEC_NEAR(cyl.normalAt(up.at(*bottom)), Vec3(0, 0, -1), 1e-12);
    }
}

TEST(cylinder_is_cut_to_its_length) {
    const Cylinder cyl(Point3(0, 0, 0), Point3(0, 0, 2), 1.0, kMat);
    CHECK(!cyl.intersect(Ray{Point3(-5, 0, 2.5), Vec3(1, 0, 0)}, 0, kInf));  // above the top
    CHECK(!cyl.intersect(Ray{Point3(2, 0, -5), Vec3(0, 0, 1)}, 0, kInf));    // parallel, outside
    // From inside, the ray leaves through the side.
    const auto t = cyl.intersect(Ray{Point3(0, 0, 1), Vec3(0, 1, 0)}, 1e-9, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 1.0, 1e-12);
}

TEST(cylinder_along_any_axis) {
    // Tilted: from (1, 1, 1) along (1, 1, 0). Its axis passes through (3, 3, 1),
    // so a ray straight down onto that point hits the side 0.5 above it.
    const Cylinder cyl(Point3(1, 1, 1), Point3(5, 5, 1), 0.5, kMat);
    const auto t = cyl.intersect(Ray{Point3(3, 3, 10), Vec3(0, 0, -1)}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 8.5, 1e-12);
    CHECK_VEC_NEAR(cyl.normalAt(Point3(3, 3, 1.5)), Vec3(0, 0, 1), 1e-12);
}

// ---- Cone -----------------------------------------------------------------

TEST(cone_side_and_base) {
    // Base radius 1 at z = 0, apex at z = 2: radius 0.5 at z = 1.
    const Cone cone(Point3(0, 0, 0), Point3(0, 0, 2), 1.0, kMat);
    const Ray side{Point3(-5, 0, 1), Vec3(1, 0, 0)};
    const auto t = cone.intersect(side, 0, kInf);
    CHECK(t.has_value());
    if (t) {
        CHECK_NEAR(*t, 4.5, 1e-12);
        // The side leans inward with slope 1/2, so its normal tilts upward.
        CHECK_VEC_NEAR(cone.normalAt(side.at(*t)), normalize(Vec3(-2, 0, 1)), 1e-12);
    }
    const Ray up{Point3(0.2, 0, -3), Vec3(0, 0, 1)};
    const auto base = cone.intersect(up, 0, kInf);
    CHECK(base.has_value());
    if (base) {
        CHECK_NEAR(*base, 3.0, 1e-12);
        CHECK_VEC_NEAR(cone.normalAt(up.at(*base)), Vec3(0, 0, -1), 1e-12);
    }
}

TEST(cone_has_no_mirror_image_above_the_apex) {
    // The cone's equation also describes an upside-down cone above the apex.
    const Cone cone(Point3(0, 0, 0), Point3(0, 0, 2), 1.0, kMat);
    CHECK(!cone.intersect(Ray{Point3(-5, 0, 3), Vec3(1, 0, 0)}, 0, kInf));
    CHECK(!cone.intersect(Ray{Point3(0, 0, 5), Vec3(0, 0, 1)}, 0, kInf));
}

TEST(cone_ray_parallel_to_the_side) {
    // A ray parallel to one side line makes the quadratic's t^2 term vanish;
    // it can still hit the opposite side. Here: x = 0.8 - s, z = 0.1 + 2s
    // meets the side x = -(1 - z/2) at s = 0.875.
    const Cone cone(Point3(0, 0, 0), Point3(0, 0, 2), 1.0, kMat);
    const Vec3 d = normalize(Vec3(-1, 0, 2));
    const auto t = cone.intersect(Ray{Point3(0.8, 0, 0.1), d}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 0.875 * std::sqrt(5.0), 1e-9);
}

TEST(cone_normal_at_the_apex_is_finite) {
    const Cone cone(Point3(0, 0, 0), Point3(0, 0, 2), 1.0, kMat);
    const Vec3 n = cone.normalAt(Point3(0, 0, 2));
    CHECK(isFinite(n));
    CHECK_NEAR(length(n), 1.0, 1e-12);
}

// ---- Box ------------------------------------------------------------------

// ---- LocalFrame -------------------------------------------------------------

TEST(frame_turns_about_x_then_y_then_z) {
    // Follow the local x axis through turns of 90 degrees about x (no
    // change), then y (x goes to -z), then z (-z stays put).
    const LocalFrame frame = LocalFrame::rotated(Point3(1, 2, 3), Vec3(90, 90, 90));
    CHECK_VEC_NEAR(frame.axis(0), Vec3(0, 0, -1), 1e-12);
    // Local y: about x it goes to z; about y, z goes to x; about z, x goes to y.
    CHECK_VEC_NEAR(frame.axis(1), Vec3(0, 1, 0), 1e-12);
    CHECK_VEC_NEAR(frame.pointToWorld(Point3(0, 1, 0)), Point3(1, 3, 3), 1e-12);
    CHECK_VEC_NEAR(frame.pointToLocal(Point3(1, 3, 3)), Point3(0, 1, 0), 1e-12);
}

TEST(box_faces) {
    // The box from (-1, -1, -1) to (1, 2, 3).
    const Box box(Point3(0, 0.5, 1), Vec3(2, 3, 4), Vec3(0), kMat);
    const Ray ray{Point3(0, 0, -5), Vec3(0, 0, 1)};
    const auto t = box.intersect(ray, 0, kInf);
    CHECK(t.has_value());
    if (t) {
        CHECK_NEAR(*t, 4.0, 1e-12);
        CHECK_VEC_NEAR(box.normalAt(ray.at(*t)), Vec3(0, 0, -1), 1e-12);
    }
    CHECK_VEC_NEAR(box.normalAt(Point3(0.2, 2, 1)), Vec3(0, 1, 0), 1e-12);
    CHECK_VEC_NEAR(box.normalAt(Point3(-1, 0.5, 2.9)), Vec3(-1, 0, 0), 1e-12);
}

TEST(box_misses_and_inside) {
    const Box box(Point3(0, 0.5, 1), Vec3(2, 3, 4), Vec3(0), kMat);
    CHECK(!box.intersect(Ray{Point3(0, 3, -5), Vec3(0, 0, 1)}, 0, kInf));  // parallel, above
    CHECK(!box.intersect(Ray{Point3(-5, 0, 0), Vec3(1, 1, 0)}, 0, kInf));  // passes beside it
    CHECK(!box.intersect(Ray{Point3(0, 0, -5), Vec3(0, 0, -1)}, 0, kInf));  // pointing away
    const auto t = box.intersect(Ray{Point3(0, 0, 0), Vec3(1, 0, 0)}, 1e-9, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 1.0, 1e-12);
}

TEST(rotated_box) {
    // A cube of side 2 turned 45 degrees about z presents an edge to a ray
    // along x, sqrt(2) from the center instead of 1.
    const Box box(Point3(0, 0, 0), Vec3(2, 2, 2), Vec3(0, 0, 45), kMat);
    const auto t = box.intersect(Ray{Point3(-5, 0, 0), Vec3(1, 0, 0)}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 5.0 - std::sqrt(2.0), 1e-12);
    CHECK_VEC_NEAR(box.normalAt(Point3(0.5, -0.5, 0.2) * std::sqrt(2.0)), normalize(Vec3(1, -1, 0)), 1e-12);
    const AABB b = box.bounds();
    CHECK_NEAR(b.hi.x, std::sqrt(2.0), 1e-12);
    CHECK_NEAR(b.hi.z, 1.0, 1e-12);
}

// ---- Disk and rectangle -------------------------------------------------------

TEST(disk_hit_inside_and_miss_outside) {
    // A disk of radius 2 facing up, at height 1.
    const Disk disk(Point3(0, 1, 0), Vec3(0, 3, 0), 2.0, kMat);
    const auto t = disk.intersect(Ray{Point3(1.5, 5, 0), Vec3(0, -1, 0)}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 4.0, 1e-12);
    CHECK(!disk.intersect(Ray{Point3(1.5, 5, 1.5), Vec3(0, -1, 0)}, 0, kInf));  // 2.12 from the center
    CHECK(!disk.intersect(Ray{Point3(0, 5, 0), Vec3(1, 0, 0)}, 0, kInf));       // parallel
    CHECK_VEC_NEAR(disk.normalAt(Point3(0, 1, 0)), Vec3(0, 1, 0), 1e-12);
    CHECK(!disk.isSolid());
}

TEST(rectangle_lies_flat_then_turns) {
    // 4 wide (x) and 2 deep (z), lying flat at the origin, facing up.
    const Rectangle flat(Point3(0, 0, 0), 4.0, 2.0, Vec3(0), kMat);
    CHECK(flat.intersect(Ray{Point3(1.9, 3, 0.9), Vec3(0, -1, 0)}, 0, kInf).has_value());
    CHECK(!flat.intersect(Ray{Point3(1.9, 3, 1.1), Vec3(0, -1, 0)}, 0, kInf));
    CHECK(!flat.intersect(Ray{Point3(2.1, 3, 0.0), Vec3(0, -1, 0)}, 0, kInf));
    CHECK_VEC_NEAR(flat.normalAt(Point3(0, 0, 0)), Vec3(0, 1, 0), 1e-12);

    // Turned 90 degrees about x, it stands up as a wall facing +z, 2 tall.
    const Rectangle wall(Point3(0, 0, -3), 4.0, 2.0, Vec3(90, 0, 0), kMat);
    const auto t = wall.intersect(Ray{Point3(1.5, 0.9, 0), Vec3(0, 0, -1)}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 3.0, 1e-12);
    CHECK(!wall.intersect(Ray{Point3(0, 1.1, 0), Vec3(0, 0, -1)}, 0, kInf));
    CHECK_VEC_NEAR(wall.normalAt(Point3(0, 0, -3)), Vec3(0, 0, 1), 1e-12);
}

// ---- Capsule ------------------------------------------------------------------

TEST(capsule_side_and_ends) {
    // From (0, 0, 0) to (0, 2, 0), radius 0.5.
    const Capsule capsule(Point3(0, 0, 0), Point3(0, 2, 0), 0.5, kMat);
    const auto side = capsule.intersect(Ray{Point3(-5, 1, 0), Vec3(1, 0, 0)}, 0, kInf);
    const auto top = capsule.intersect(Ray{Point3(0, 5, 0), Vec3(0, -1, 0)}, 0, kInf);
    const auto bottom = capsule.intersect(Ray{Point3(0, -5, 0), Vec3(0, 1, 0)}, 0, kInf);
    CHECK(side && top && bottom);
    if (side) CHECK_NEAR(*side, 4.5, 1e-12);
    if (top) CHECK_NEAR(*top, 2.5, 1e-12);
    if (bottom) CHECK_NEAR(*bottom, 4.5, 1e-12);
    CHECK_VEC_NEAR(capsule.normalAt(Point3(-0.5, 1, 0)), Vec3(-1, 0, 0), 1e-12);
    CHECK_VEC_NEAR(capsule.normalAt(Point3(0, 2.5, 0)), Vec3(0, 1, 0), 1e-12);
    // On the rounded end, 45 degrees up: it points straight out from the end's center.
    const Point3 onEnd = Point3(0, 2, 0) + 0.5 * normalize(Vec3(1, 1, 0));
    CHECK_VEC_NEAR(capsule.normalAt(onEnd), normalize(Vec3(1, 1, 0)), 1e-12);
    // Just past the end of the side, a ray along x misses the cylinder
    // part but still clips the rounded end.
    const auto clip = capsule.intersect(Ray{Point3(-5, 2.3, 0), Vec3(1, 0, 0)}, 0, kInf);
    CHECK(clip.has_value());
    if (clip) CHECK_NEAR(*clip, 5.0 - std::sqrt(0.25 - 0.09), 1e-12);
}

TEST(capsule_from_inside_hits_the_far_wall_only) {
    // Glass needs the exit point. From the center, looking toward an end,
    // the first surface is the end's far side, not the parts of the end
    // spheres that lie inside the capsule.
    const Capsule capsule(Point3(0, 0, 0), Point3(0, 2, 0), 0.5, kMat);
    const auto up = capsule.intersect(Ray{Point3(0, 1, 0), Vec3(0, 1, 0)}, 1e-9, kInf);
    CHECK(up.has_value());
    if (up) CHECK_NEAR(*up, 1.5, 1e-12);
    const auto slanted = capsule.intersect(Ray{Point3(0, 1, 0), normalize(Vec3(1, -1, 0))}, 1e-9, kInf);
    CHECK(slanted.has_value());
    if (slanted) CHECK_NEAR(*slanted, 0.5 * std::sqrt(2.0), 1e-12);  // leaves through the side at y = 0.5
}

// ---- All bounded shapes -----------------------------------------------------

TEST(hit_points_are_inside_bounds_and_normals_are_unit) {
    // The BVH skips a shape whenever a ray misses its bounds(), so a box that
    // is too small makes parts of the shape silently vanish.
    std::vector<std::unique_ptr<Primitive>> shapes;
    shapes.push_back(std::make_unique<Sphere>(Point3(0.5, 0, 0), 1.5, kMat));
    shapes.push_back(std::make_unique<Ellipsoid>(Point3(0, 0, 0), Vec3(2, 1, 0.5), Vec3(20, 70, 0), kMat));
    shapes.push_back(std::make_unique<Torus>(Point3(0.2, 0, 0), Vec3(1, 2, 0.5), 1.5, 0.4, kMat));
    shapes.push_back(std::make_unique<Cylinder>(Point3(-1, -1, 0), Point3(1, 1.5, 0.5), 0.7, kMat));
    shapes.push_back(std::make_unique<Cone>(Point3(0, -1, 0.5), Point3(0.5, 1.5, -1), 1.2, kMat));
    shapes.push_back(std::make_unique<Box>(Point3(0.25, 0, -0.5), Vec3(2.5, 1, 3), Vec3(30, -40, 25), kMat));
    shapes.push_back(std::make_unique<Disk>(Point3(0.2, 0.1, 0), Vec3(1, 2, -1), 1.6, kMat));
    shapes.push_back(std::make_unique<Rectangle>(Point3(0, 0.3, 0), 2.5, 1.5, Vec3(20, 30, 40), kMat));
    shapes.push_back(std::make_unique<Capsule>(Point3(-1, -0.5, 0.3), Point3(0.8, 1, -0.4), 0.6, kMat));

    std::mt19937 rng(11);
    std::uniform_real_distribution<double> unit(-1.0, 1.0);
    for (const auto& shape : shapes) {
        const AABB box = shape->bounds();
        int hits = 0;
        for (int i = 0; i < 500; ++i) {
            const Point3 origin = 8.0 * normalize(Vec3(unit(rng), unit(rng), unit(rng)));
            const Point3 target(2 * unit(rng), 2 * unit(rng), 2 * unit(rng));
            const Ray ray{origin, normalize(target - origin)};
            const auto hit = shape->intersect(ray, 0, kInf);
            if (!hit) continue;
            ++hits;
            const Point3 p = ray.at(*hit);
            for (int k = 0; k < 3; ++k) CHECK(p[k] >= box.lo[k] - 1e-9 && p[k] <= box.hi[k] + 1e-9);
            CHECK_NEAR(length(shape->normalAt(p)), 1.0, 1e-9);
            // From outside, the first hit on a solid faces the ray. (Flat
            // shapes have no outside: their normal may face either way.)
            if (shape->isSolid()) CHECK(dot(shape->normalAt(p), ray.direction) < 0.0);
        }
        CHECK(hits > 50);
    }
}
