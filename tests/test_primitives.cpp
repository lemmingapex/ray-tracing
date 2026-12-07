#include <cmath>
#include <limits>

#include "geometry/Box.h"
#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/Ellipsoid.h"
#include "geometry/Plane.h"
#include "geometry/Sphere.h"
#include "geometry/Torus.h"
#include "geometry/Triangle.h"
#include "math/Mat3.h"
#include "test.h"

using namespace rt;

namespace {
constexpr double kInf = std::numeric_limits<double>::infinity();
const Material kMat{};
}  // namespace

// ---- Sphere ---------------------------------------------------------------

TEST(sphere_hit_head_on) {
    const Sphere s(Point3(0, 0, 0), 1.0, kMat);
    const auto t = s.intersect(Ray{Point3(0, 0, -5), Vec3(0, 0, 1)}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 4.0, 1e-12);
}

TEST(sphere_miss) {
    const Sphere s(Point3(0, 0, 0), 1.0, kMat);
    CHECK(!s.intersect(Ray{Point3(0, 2, -5), Vec3(0, 0, 1)}, 0, kInf));
    CHECK(!s.intersect(Ray{Point3(0, 0, -5), Vec3(0, 0, -1)}, 0, kInf));  // sphere behind the ray
}

TEST(sphere_from_inside_hits_far_side) {
    const Sphere s(Point3(0, 0, 0), 2.0, kMat);
    const auto t = s.intersect(Ray{Point3(0, 0, 0), Vec3(1, 0, 0)}, 1e-9, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 2.0, 1e-12);
}

TEST(sphere_respects_t_range) {
    const Sphere s(Point3(0, 0, 0), 1.0, kMat);
    const Ray r{Point3(0, 0, -5), Vec3(0, 0, 1)};
    CHECK(!s.intersect(r, 0, 3.9));        // hit at 4 is beyond tMax
    const auto far = s.intersect(r, 4.5, kInf);  // skip the near hit -> far hit at 6
    CHECK(far.has_value());
    if (far) CHECK_NEAR(*far, 6.0, 1e-12);
}

TEST(sphere_normal_points_outward) {
    const Sphere s(Point3(1, 2, 3), 2.0, kMat);
    CHECK_VEC_NEAR(s.normalAt(Point3(3, 2, 3)), Vec3(1, 0, 0), 1e-15);
    CHECK_VEC_NEAR(s.normalAt(Point3(1, 0, 3)), Vec3(0, -1, 0), 1e-15);
}

TEST(sphere_bounds) {
    const AABB b = Sphere(Point3(1, 2, 3), 0.5, kMat).bounds();
    CHECK_VEC_NEAR(b.lo, Point3(0.5, 1.5, 2.5), 0);
    CHECK_VEC_NEAR(b.hi, Point3(1.5, 2.5, 3.5), 0);
}

// ---- Triangle -------------------------------------------------------------

TEST(triangle_hit_inside) {
    const Triangle tri(Point3(0, 0, 0), Point3(1, 0, 0), Point3(0, 1, 0), kMat);
    const auto t = tri.intersect(Ray{Point3(0.25, 0.25, 5), Vec3(0, 0, -1)}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 5.0, 1e-12);
}

TEST(triangle_miss_outside_each_edge) {
    const Triangle tri(Point3(0, 0, 0), Point3(1, 0, 0), Point3(0, 1, 0), kMat);
    const Vec3 down(0, 0, -1);
    CHECK(!tri.intersect(Ray{Point3(-0.1, 0.5, 5), down}, 0, kInf));  // u < 0
    CHECK(!tri.intersect(Ray{Point3(0.5, -0.1, 5), down}, 0, kInf));  // v < 0
    CHECK(!tri.intersect(Ray{Point3(0.6, 0.6, 5), down}, 0, kInf));   // u + v > 1
}

TEST(triangle_hit_from_behind) {
    // Triangles are two-sided: winding order must not matter.
    const Triangle tri(Point3(0, 0, 0), Point3(1, 0, 0), Point3(0, 1, 0), kMat);
    CHECK(tri.intersect(Ray{Point3(0.25, 0.25, -5), Vec3(0, 0, 1)}, 0, kInf).has_value());
}

TEST(triangle_parallel_ray_misses) {
    // For a ray parallel to the triangle, the intersection math would divide
    // by zero; the code must recognize the case and report a miss.
    const Triangle tri(Point3(0, 0, 0), Point3(1, 0, 0), Point3(0, 1, 0), kMat);
    CHECK(!tri.intersect(Ray{Point3(-1, 0.25, 0), Vec3(1, 0, 0)}, 0, kInf));
    CHECK(!tri.intersect(Ray{Point3(-1, 0.25, 1), Vec3(1, 0, 0)}, 0, kInf));
}

TEST(triangle_degenerate_never_hit) {
    const Triangle tri(Point3(0, 0, 0), Point3(1, 1, 1), Point3(2, 2, 2), kMat);
    CHECK(!tri.intersect(Ray{Point3(1, 1, 5), Vec3(0, 0, -1)}, 0, kInf));
}

TEST(triangle_normal_is_unit_and_perpendicular) {
    const Point3 a(0, 0, 0), b(2, 0, 1), c(0, 3, 0);
    const Triangle tri(a, b, c, kMat);
    const Vec3 n = tri.normalAt(a);
    CHECK_NEAR(length(n), 1.0, 1e-15);
    CHECK_NEAR(dot(n, b - a), 0.0, 1e-12);
    CHECK_NEAR(dot(n, c - a), 0.0, 1e-12);
}

// ---- Ellipsoid ------------------------------------------------------------

TEST(ellipsoid_axis_aligned_hits) {
    const Ellipsoid e(Point3(0, 0, 0), Vec3(3, 2, 1), Vec3(0), kMat);
    auto hitX = e.intersect(Ray{Point3(-10, 0, 0), Vec3(1, 0, 0)}, 0, kInf);
    auto hitY = e.intersect(Ray{Point3(0, -10, 0), Vec3(0, 1, 0)}, 0, kInf);
    auto hitZ = e.intersect(Ray{Point3(0, 0, -10), Vec3(0, 0, 1)}, 0, kInf);
    CHECK(hitX && hitY && hitZ);
    if (hitX) CHECK_NEAR(*hitX, 7.0, 1e-12);
    if (hitY) CHECK_NEAR(*hitY, 8.0, 1e-12);
    if (hitZ) CHECK_NEAR(*hitZ, 9.0, 1e-12);
}

TEST(ellipsoid_with_equal_axes_matches_sphere) {
    const Ellipsoid e(Point3(1, 2, 3), Vec3(1.5), Vec3(33, -71, 10), kMat);
    const Sphere s(Point3(1, 2, 3), 1.5, kMat);
    const Ray r{Point3(-4, 0, 1), normalize(Vec3(5, 2.2, 2.1))};
    const auto te = e.intersect(r, 0, kInf), ts = s.intersect(r, 0, kInf);
    CHECK(te && ts);
    if (te && ts) {
        CHECK_NEAR(*te, *ts, 1e-9);
        CHECK_VEC_NEAR(e.normalAt(r.at(*te)), s.normalAt(r.at(*ts)), 1e-9);
    }
}

TEST(ellipsoid_normal_is_gradient_not_radial) {
    // On a flattened ellipsoid the normal at (a/sqrt2, b/sqrt2, 0) is
    // proportional to (x/a^2, y/b^2, 0), NOT to the radial vector (x, y, 0).
    // Using the radial vector is a tempting shortcut that shades ellipsoids wrongly.
    const double a = 4, b = 1;
    const Ellipsoid e(Point3(0, 0, 0), Vec3(a, b, 1), Vec3(0), kMat);
    const Point3 p(a / std::sqrt(2.0), b / std::sqrt(2.0), 0);
    const Vec3 expected = normalize(Vec3(p.x / (a * a), p.y / (b * b), 0));
    CHECK_VEC_NEAR(e.normalAt(p), expected, 1e-12);
}

TEST(ellipsoid_rotation_matches_convention) {
    // A cigar along x, turned 90 degrees about y. That turn carries the x
    // axis onto -z, so the long axis now lies along z.
    const Ellipsoid e(Point3(0, 0, 0), Vec3(3, 1, 1), Vec3(0, 90, 0), kMat);
    const auto alongZ = e.intersect(Ray{Point3(0, 0, -10), Vec3(0, 0, 1)}, 0, kInf);
    const auto alongX = e.intersect(Ray{Point3(-10, 0, 0), Vec3(1, 0, 0)}, 0, kInf);
    CHECK(alongZ && alongX);
    if (alongZ) CHECK_NEAR(*alongZ, 7.0, 1e-9);
    if (alongX) CHECK_NEAR(*alongX, 9.0, 1e-9);
}

TEST(ellipsoid_turns_about_x_before_y) {
    // A cigar along y. Turning 90 degrees about x lays it along z; turning
    // that 90 degrees about y swings it round to x. (Turning about y first
    // would leave it along y, and then x would lay it along z.)
    const Ellipsoid e(Point3(0, 0, 0), Vec3(1, 3, 1), Vec3(90, 90, 0), kMat);
    const auto alongX = e.intersect(Ray{Point3(-10, 0, 0), Vec3(1, 0, 0)}, 0, kInf);
    const auto alongZ = e.intersect(Ray{Point3(0, 0, -10), Vec3(0, 0, 1)}, 0, kInf);
    CHECK(alongX && alongZ);
    if (alongX) CHECK_NEAR(*alongX, 7.0, 1e-9);
    if (alongZ) CHECK_NEAR(*alongZ, 9.0, 1e-9);
}

TEST(ellipsoid_bounds_contain_surface) {
    const Ellipsoid e(Point3(1, -2, 0.5), Vec3(3, 1, 0.5), Vec3(30, 60, 15), kMat);
    const AABB box = e.bounds();
    // Shoot rays from the center in many directions; every surface point
    // must lie inside the box, and the box should be tight.
    const Point3 c(1, -2, 0.5);
    Vec3 reach(0.0);
    for (int i = 0; i < 40; ++i) {
        for (int j = 0; j < 40; ++j) {
            const double theta = kPi * (i + 0.5) / 40, phi = 2 * kPi * j / 40;
            const Vec3 d(std::sin(theta) * std::cos(phi), std::sin(theta) * std::sin(phi), std::cos(theta));
            const auto t = e.intersect(Ray{c, d}, 0, kInf);
            CHECK(t.has_value());
            if (!t) continue;
            const Point3 p = c + *t * d;
            for (int k = 0; k < 3; ++k) {
                CHECK(p[k] >= box.lo[k] - 1e-9 && p[k] <= box.hi[k] + 1e-9);
                reach[k] = std::max(reach[k], std::fabs(p[k] - c[k]));
            }
        }
    }
    for (int k = 0; k < 3; ++k) CHECK(reach[k] > 0.97 * (box.hi[k] - c[k]));
}

// ---- Plane ----------------------------------------------------------------

TEST(plane_hit_and_parallel_miss) {
    const Plane floor(Point3(0, -1, 0), Vec3(0, 5, 0), kMat);  // normal gets normalized
    const auto t = floor.intersect(Ray{Point3(0, 1, 0), normalize(Vec3(1, -1, 0))}, 0, kInf);
    CHECK(t.has_value());
    if (t) CHECK_NEAR(*t, 2.0 * std::sqrt(2.0), 1e-12);
    CHECK(!floor.intersect(Ray{Point3(0, 1, 0), Vec3(1, 0, 0)}, 0, kInf));
    CHECK(!floor.intersect(Ray{Point3(0, 1, 0), Vec3(0, 1, 0)}, 0, kInf));  // pointing away
    CHECK_VEC_NEAR(floor.normalAt(Point3(3, -1, 7)), Vec3(0, 1, 0), 0);
    CHECK(!floor.isBounded());
}

// ---- transformed() --------------------------------------------------------

TEST(transformed_primitives_are_hit_at_scaled_distance) {
    // Move a shape and a ray by the same similarity: the ray must hit the
    // moved shape at the corresponding point, `scale` times farther along,
    // and the normal there must be the rotated original normal.
    Similarity t;
    t.rotation = Mat3::rotation(Vec3(0.3, -1, 0.8), 2.2);
    t.scale = 2.5;
    t.translation = Vec3(-120, 45, 300);

    const Sphere sphere(Point3(0.2, -0.1, 0.3), 1.0, kMat);
    const Triangle triangle(Point3(-1, -1, 0.5), Point3(2, -1, 0), Point3(0, 2, 0.2), kMat);
    const Ellipsoid ellipsoid(Point3(0, 0.1, 0), Vec3(2, 1, 0.5), Vec3(30, -50, 20), kMat);
    const Plane plane(Point3(0, 0, 0.7), Vec3(0.1, 0.2, 1), kMat);
    const Torus torus(Point3(0, 0.1, 0), Vec3(0.3, 1, 0.2), 1.5, 0.5, kMat);
    const Cylinder cylinder(Point3(0, -1, 0), Point3(0.2, 1, 0.3), 0.8, kMat);
    const Cone cone(Point3(0, -1, 0), Point3(0, 1.5, 0.2), 1.0, kMat);
    const Box box(Point3(0, -0.1, -0.25), Vec3(2, 1.8, 1.5), Vec3(10, 20, 30), kMat);
    const Primitive* shapes[] = {&sphere, &triangle, &ellipsoid, &plane, &torus, &cylinder, &cone, &box};

    const Ray ray{Point3(0.1, 0.2, -6), normalize(Vec3(0.02, -0.03, 1))};
    const Ray moved{t.point(ray.origin), t.direction(ray.direction)};

    for (const Primitive* shape : shapes) {
        const auto copy = shape->transformed(t);
        const auto before = shape->intersect(ray, 0, kInf);
        const auto after = copy->intersect(moved, 0, kInf);
        CHECK(before && after);
        if (!before || !after) continue;
        CHECK_NEAR(*after, t.scale * *before, 1e-9);
        const Vec3 n = shape->normalAt(ray.at(*before));
        CHECK_VEC_NEAR(copy->normalAt(moved.at(*after)), t.direction(n), 1e-9);
        CHECK_EQ(copy->isBounded(), shape->isBounded());
    }
}

TEST(transformed_ellipsoid_bounds_stay_tight) {
    // Turn and shrink a cigar-shaped ellipsoid: its tip must be where the
    // turn puts it, and still inside its bounding box.
    Similarity t;
    t.rotation = Mat3::rotation(Vec3(1, 1, 1), 0.9);
    t.scale = 0.5;
    const Ellipsoid e(Point3(0, 0, 0), Vec3(4, 1, 1), Vec3(0), kMat);
    const auto copy = e.transformed(t);
    // The long axis (x) now points along t.rotation * x; the surface is 2 away.
    const Vec3 longAxis = t.direction(Vec3(1, 0, 0));
    const auto hit = copy->intersect(Ray{-10 * longAxis, longAxis}, 0, kInf);
    CHECK(hit.has_value());
    if (hit) CHECK_NEAR(*hit, 8.0, 1e-9);
    const AABB box = copy->bounds();
    const Point3 tip = 2.0 * longAxis;
    for (int k = 0; k < 3; ++k) CHECK(tip[k] >= box.lo[k] - 1e-9 && tip[k] <= box.hi[k] + 1e-9);
}
