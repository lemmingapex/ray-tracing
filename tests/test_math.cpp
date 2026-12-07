#include <vector>

#include "geometry/AABB.h"
#include "math/Mat3.h"
#include "math/Polynomial.h"
#include "math/Transform.h"
#include "math/Vec3.h"
#include "test.h"

using namespace rt;

TEST(vec3_arithmetic) {
    const Vec3 a(1, 2, 3), b(4, 5, 6);
    CHECK_VEC_NEAR(a + b, Vec3(5, 7, 9), 0);
    CHECK_VEC_NEAR(b - a, Vec3(3, 3, 3), 0);
    CHECK_VEC_NEAR(a * 2.0, Vec3(2, 4, 6), 0);
    CHECK_VEC_NEAR(2.0 * a, Vec3(2, 4, 6), 0);
    CHECK_VEC_NEAR(a * b, Vec3(4, 10, 18), 0);
    CHECK_VEC_NEAR(-a, Vec3(-1, -2, -3), 0);
    CHECK_VEC_NEAR(b / 2.0, Vec3(2, 2.5, 3), 1e-15);
}

TEST(vec3_dot_and_cross) {
    const Vec3 x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
    CHECK_EQ(dot(x, y), 0.0);
    CHECK_EQ(dot(Vec3(1, 2, 3), Vec3(4, 5, 6)), 32.0);
    // Right-hand rule.
    CHECK_VEC_NEAR(cross(x, y), z, 0);
    CHECK_VEC_NEAR(cross(y, z), x, 0);
    CHECK_VEC_NEAR(cross(y, x), -z, 0);
    // The cross product is perpendicular to both inputs.
    const Vec3 a(1, 2, 3), b(-2, 0.5, 4);
    CHECK_NEAR(dot(cross(a, b), a), 0.0, 1e-12);
    CHECK_NEAR(dot(cross(a, b), b), 0.0, 1e-12);
}

TEST(vec3_length_and_normalize) {
    CHECK_EQ(length(Vec3(3, 4, 0)), 5.0);
    CHECK_NEAR(length(normalize(Vec3(1, -7, 2.5))), 1.0, 1e-15);
}

TEST(vec3_reflect) {
    // A ray going down-right bounces off a floor (normal up) going up-right.
    CHECK_VEC_NEAR(reflect(Vec3(1, -1, 0), Vec3(0, 1, 0)), Vec3(1, 1, 0), 1e-15);
    // Head-on: straight back.
    CHECK_VEC_NEAR(reflect(Vec3(0, 0, -1), Vec3(0, 0, 1)), Vec3(0, 0, 1), 1e-15);
}

TEST(mat3_rotations) {
    const Vec3 x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
    const double quarter = degreesToRadians(90);
    CHECK_VEC_NEAR(Mat3::rotationX(quarter) * y, z, 1e-15);
    CHECK_VEC_NEAR(Mat3::rotationY(quarter) * z, x, 1e-15);
    // A rotation's transpose is its inverse.
    const Mat3 r = Mat3::rotationX(0.3) * Mat3::rotationY(-1.1);
    const Vec3 v(0.2, -3, 7);
    CHECK_VEC_NEAR(r.transposed() * (r * v), v, 1e-12);
}

TEST(mat3_multiply) {
    const Mat3 a = Mat3::diagonal(2, 3, 4);
    const Mat3 b = Mat3::rotationX(0.7);
    const Vec3 v(1, 2, 3);
    CHECK_VEC_NEAR((a * b) * v, a * (b * v), 1e-12);
}

TEST(aabb_slab_test) {
    const AABB box(Point3(-1, -1, -1), Point3(1, 1, 1));
    auto hits = [&](const Ray& r) {
        const Vec3 inv(1 / r.direction.x, 1 / r.direction.y, 1 / r.direction.z);
        return box.hit(r, inv, 0.0, 1e30);
    };
    CHECK(hits(Ray{Point3(0, 0, -5), Vec3(0, 0, 1)}));
    CHECK(!hits(Ray{Point3(0, 0, -5), Vec3(0, 0, -1)}));  // pointing away
    CHECK(!hits(Ray{Point3(3, 0, -5), Vec3(0, 0, 1)}));   // passes beside
    CHECK(hits(Ray{Point3(0, 0, 0), Vec3(1, 0, 0)}));     // starts inside
    // Axis-parallel ray exactly on a face (exercises 0 * inf = NaN handling).
    CHECK(hits(Ray{Point3(-5, 1, 0), Vec3(1, 0, 0)}));
    CHECK(hits(Ray{Point3(-5, 0.5, 0), normalize(Vec3(1, 0.01, 0))}));
}

TEST(mat3_axis_angle_rotation) {
    // Matches the axis-specific rotations...
    CHECK_VEC_NEAR(Mat3::rotation(Vec3(1, 0, 0), 0.4) * Vec3(1, 2, 3), Mat3::rotationX(0.4) * Vec3(1, 2, 3), 1e-12);
    CHECK_VEC_NEAR(Mat3::rotation(Vec3(0, 3, 0), -1.2) * Vec3(1, 2, 3), Mat3::rotationY(-1.2) * Vec3(1, 2, 3), 1e-12);
    // ...leaves its axis alone, and preserves lengths and angles.
    const Vec3 axis(1, -2, 0.5);
    const Mat3 r = Mat3::rotation(axis, 2.1);
    CHECK_VEC_NEAR(r * axis, axis, 1e-12);
    const Vec3 a(0.3, 1, -2), b(-1, 0.5, 4);
    CHECK_NEAR(length(r * a), length(a), 1e-12);
    CHECK_NEAR(dot(r * a, r * b), dot(a, b), 1e-12);
    // A quarter turn about z takes x to y.
    CHECK_VEC_NEAR(Mat3::rotation(Vec3(0, 0, 1), kPi / 2) * Vec3(1, 0, 0), Vec3(0, 1, 0), 1e-15);
}

TEST(similarity_maps_points_vectors_and_directions) {
    Similarity t;
    t.rotation = Mat3::rotation(Vec3(0, 0, 1), kPi / 2);  // x -> y
    t.scale = 2;
    t.translation = Vec3(10, 0, 0);
    CHECK_VEC_NEAR(t.point(Point3(1, 0, 0)), Point3(10, 2, 0), 1e-12);
    CHECK_VEC_NEAR(t.vector(Vec3(1, 0, 0)), Vec3(0, 2, 0), 1e-12);
    CHECK_VEC_NEAR(t.direction(Vec3(1, 0, 0)), Vec3(0, 1, 0), 1e-12);
}

// ---- Polynomial roots ------------------------------------------------------

namespace {

/// Expands (x - r0)(x - r1)... into coefficients, highest power first.
std::vector<double> fromRoots(const std::vector<double>& roots) {
    std::vector<double> c{1.0};
    for (double r : roots) {
        std::vector<double> next(c.size() + 1, 0.0);
        for (std::size_t i = 0; i < c.size(); ++i) {
            next[i] += c[i];
            next[i + 1] -= r * c[i];
        }
        c = next;
    }
    return c;
}

}  // namespace

TEST(quadratic_roots) {
    double r[2];
    CHECK_EQ(poly::solveQuadratic(1, -4, 3, r), 2);  // (x-1)(x-3)
    CHECK_NEAR(r[0], 1.0, 1e-15);
    CHECK_NEAR(r[1], 3.0, 1e-15);
    CHECK_EQ(poly::solveQuadratic(1, 0, 1, r), 0);   // x^2 + 1
    CHECK_EQ(poly::solveQuadratic(0, 2, -3, r), 1);  // linear: 2x - 3
    CHECK_NEAR(r[0], 1.5, 1e-15);
    // b*b >> 4ac: the textbook formula loses most digits of the small root.
    CHECK_EQ(poly::solveQuadratic(1, -1e8, 1, r), 2);
    CHECK_NEAR(r[0], 1e-8, 1e-22);
}

TEST(cubic_roots) {
    double r[3];
    CHECK_EQ(poly::solveCubic(1, -6, 11, -6, r), 3);  // (x-1)(x-2)(x-3)
    CHECK_NEAR(r[0], 1.0, 1e-12);
    CHECK_NEAR(r[1], 2.0, 1e-12);
    CHECK_NEAR(r[2], 3.0, 1e-12);
    CHECK_EQ(poly::solveCubic(2, 0, 0, -2, r), 1);  // 2x^3 - 2: one real root
    CHECK_NEAR(r[0], 1.0, 1e-12);
    CHECK_EQ(poly::solveCubic(1, 0, -3, 2, r), 2);  // (x-1)^2 (x+2): a double root
    CHECK_NEAR(r[0], -2.0, 1e-12);
    CHECK_NEAR(r[1], 1.0, 1e-12);
}

TEST(quartic_roots) {
    const std::vector<std::vector<double>> cases = {
        {1, 2, 3, 4},
        {-0.5, 0.25, 7, 12},       // spread out, like a ray crossing a torus twice
        {0, 1, 2, 3},              // a root at zero takes a different path
        {-3, -1e-3, 1e-3, 3},      // two roots close together
        {-2.5, -2.4, 1.1, 1.3},
    };
    for (const auto& expected : cases) {
        const std::vector<double> c = fromRoots(expected);
        double r[4];
        CHECK_EQ(poly::solveQuartic(c[0], c[1], c[2], c[3], c[4], r), 4);
        for (int i = 0; i < 4; ++i) CHECK_NEAR(r[i], expected[i], 1e-9);
    }
    double r[4];
    CHECK_EQ(poly::solveQuartic(1, 0, 0, 0, 1, r), 0);  // x^4 + 1
    CHECK_EQ(poly::solveQuartic(1, 0, 0, 0, -1, r), 2);  // (x^2 - 1)(x^2 + 1)
    CHECK_NEAR(r[0], -1.0, 1e-12);
    CHECK_NEAR(r[1], 1.0, 1e-12);
    // Scaling all coefficients doesn't change the roots.
    CHECK_EQ(poly::solveQuartic(3, -30, 105, -150, 72, r), 4);  // 3 (x-1)(x-2)(x-3)(x-4)
    for (int i = 0; i < 4; ++i) CHECK_NEAR(r[i], i + 1.0, 1e-9);
}
