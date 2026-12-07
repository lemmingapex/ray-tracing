#include <cmath>
#include <cstdlib>
#include <memory>
#include <random>
#include <string>

#include "geometry/Box.h"
#include "geometry/Plane.h"
#include "geometry/Rectangle.h"
#include "geometry/Sphere.h"
#include "geometry/Triangle.h"
#include "math/Mat3.h"
#include "render/Renderer.h"
#include "scene/SceneParser.h"
#include "test.h"

using namespace rt;

namespace {

Material matte(const Color& diffuse, const Color& ambient = Color(0.0)) {
    Material m;
    m.diffuse = diffuse;
    m.ambient = ambient;
    return m;
}

/// A white floor (the plane y = 0) lit from straight above, camera at the
/// side. Tests add objects and shoot rays at the floor.
Scene floorScene(const Point3& lightPosition) {
    Scene s;
    s.width = s.height = 8;
    s.camera = {Point3(0, 5, 10), Point3(-1, 4, 9), Vec3(2, 0, 0), Vec3(0, 2, 0)};
    s.lights.push_back({lightPosition, 1.0});
    s.ambientIntensity = 0.1;
    s.primitives.push_back(std::make_unique<Plane>(Point3(0, 0, 0), Vec3(0, 1, 0), matte(Color(1.0), Color(1.0))));
    return s;
}

/// Ray from high above straight down onto floor point (x, 0, z).
Ray downAt(double x, double z) { return {Point3(x, 3, z), Vec3(0, -1, 0)}; }

/// Mean absolute difference between two images, in 0..255 units.
double meanDifference(const Image& a, const Image& b) {
    const auto pa = a.toRGB8(), pb = b.toRGB8();
    double total = 0;
    for (std::size_t i = 0; i < pa.size(); ++i) total += std::abs(int(pa[i]) - int(pb[i]));
    return total / static_cast<double>(pa.size());
}

/// Fraction of pixels where some channel differs by more than `levels` (0..255).
double fractionOfPixelsDiffering(const Image& a, const Image& b, int levels) {
    const auto pa = a.toRGB8(), pb = b.toRGB8();
    int differing = 0;
    for (std::size_t i = 0; i < pa.size(); i += 3) {
        bool differs = false;
        for (std::size_t k = 0; k < 3; ++k) differs |= std::abs(int(pa[i + k]) - int(pb[i + k])) > levels;
        differing += differs;
    }
    return differing / static_cast<double>(pa.size() / 3);
}

Image renderScene(Scene& s, int width, int height, bool useBVH = true, int threads = 0) {
    s.width = width;
    s.height = height;
    s.prepare(useBVH);
    RenderOptions o;
    o.threads = threads;
    return render(s, o);
}

Image renderFile(const std::string& path, int size, bool useBVH = true, int threads = 0) {
    Scene s = loadScene(path);
    return renderScene(s, size, size, useBVH, threads);
}

/// A random rotation (any axis, any angle), scale between 1/5 and 5, and a
/// move of up to 500 units along each axis -- far enough from the origin to
/// expose precision problems.
Similarity randomSimilarity(std::mt19937& rng) {
    std::normal_distribution<double> gaussian;
    std::uniform_real_distribution<double> unit(0.0, 1.0), offset(-500.0, 500.0);
    Similarity t;
    t.rotation = Mat3::rotation(Vec3(gaussian(rng), gaussian(rng), gaussian(rng)), 2 * kPi * unit(rng));
    t.scale = std::exp(std::log(5.0) * (2 * unit(rng) - 1));
    t.translation = Vec3(offset(rng), offset(rng), offset(rng));
    return t;
}

const std::string kInputDir = std::string(RT_SOURCE_DIR) + "/input/";

}  // namespace

TEST(lambert_cosine_law) {
    // Diffuse brightness = kd * I * cos(angle between normal and light).
    Scene s = floorScene(Point3(0, 1, 0));
    s.prepare();
    RenderOptions o;
    const Color under = traceRay(s, downAt(0, 0), o);  // light straight above: cos = 1
    CHECK_NEAR(under.x, 0.1 + 1.0, 1e-9);              // ambient + diffuse
    const Color slanted = traceRay(s, downAt(1, 0), o);  // light at 45 degrees
    CHECK_NEAR(slanted.x, 0.1 + std::cos(kPi / 4), 1e-9);
}

TEST(shadow_cast_by_object_between_point_and_light) {
    Scene s = floorScene(Point3(0, 10, 0));
    s.primitives.push_back(std::make_unique<Sphere>(Point3(0, 5, 0), 1.0, matte(Color(1.0))));
    s.prepare();
    RenderOptions o;
    CHECK_NEAR(traceRay(s, Ray{Point3(0, 0.5, 0), Vec3(0, -1, 0)}, o).x, 0.1, 1e-9);  // ambient only
    CHECK(traceRay(s, downAt(5, 0), o).x > 0.5);                                     // out of the shadow
}

TEST(no_shadow_from_object_behind_the_light) {
    // Only hits between the point and the light count. A shadow test that
    // counted any hit along the shadow ray would let this sphere, which is
    // beyond the light, shadow the floor.
    Scene s = floorScene(Point3(0, 2, 0));
    s.primitives.push_back(std::make_unique<Sphere>(Point3(0, 5, 0), 1.0, matte(Color(1.0))));
    s.prepare();
    RenderOptions o;
    CHECK_NEAR(traceRay(s, Ray{Point3(0, 1, 0), Vec3(0, -1, 0)}, o).x, 1.1, 1e-9);
}

TEST(local_mode_ignores_shadows) {
    Scene s = floorScene(Point3(0, 10, 0));
    s.primitives.push_back(std::make_unique<Sphere>(Point3(0, 5, 0), 1.0, matte(Color(1.0))));
    s.prepare();
    RenderOptions o;
    o.mode = RenderMode::Local;
    CHECK_NEAR(traceRay(s, Ray{Point3(0, 0.5, 0), Vec3(0, -1, 0)}, o).x, 1.1, 1e-9);
}

TEST(flat_and_normal_modes) {
    Scene s = floorScene(Point3(0, 10, 0));
    s.primitives.push_back(std::make_unique<Sphere>(Point3(0, 5, 0), 1.0, matte(Color(0.2, 0.4, 0.6))));
    s.prepare();
    RenderOptions o;
    const Ray ontoSphereTop{Point3(0, 20, 0), Vec3(0, -1, 0)};
    o.mode = RenderMode::Flat;
    CHECK_VEC_NEAR(traceRay(s, ontoSphereTop, o), Color(0.2, 0.4, 0.6), 1e-12);
    o.mode = RenderMode::Normals;
    CHECK_VEC_NEAR(traceRay(s, ontoSphereTop, o), Color(0.5, 1.0, 0.5), 1e-12);  // normal +y -> (0.5, 1, 0.5)
}

TEST(normal_faces_the_viewer) {
    // Seen from below, the floor's normal is flipped to point down, so it
    // gets lit by a light that is also below it.
    Scene s = floorScene(Point3(0, -1, 0));
    s.prepare();
    RenderOptions o;
    CHECK_NEAR(traceRay(s, Ray{Point3(0, -3, 0), Vec3(0, 1, 0)}, o).x, 1.1, 1e-9);
}

TEST(specular_highlight) {
    // Eye and light both straight above: N, L, V and H line up, so the
    // highlight is at full strength: ks * I * 1^n.
    Scene s = floorScene(Point3(0, 3, 0));
    s.primitives.clear();
    Material m = matte(Color(0.0));
    m.specular = 0.5;
    m.shininess = 50;
    s.primitives.push_back(std::make_unique<Plane>(Point3(0, 0, 0), Vec3(0, 1, 0), m));
    s.prepare();
    RenderOptions o;
    CHECK_NEAR(traceRay(s, downAt(0, 0), o).x, 0.5, 1e-9);
    // One unit to the side, H tilts away from N and the highlight fades as cos^n.
    const Vec3 L = normalize(Vec3(-1, 3, 0)), V(0, 1, 0), H = normalize(L + V);
    CHECK_NEAR(traceRay(s, downAt(1, 0), o).x, 0.5 * std::pow(H.y, 50), 1e-9);
}

TEST(mirror_reflection) {
    // A perfect mirror floor under a red sphere. Looking down at the floor
    // right under the sphere, we see the sphere's reflection.
    Scene s;
    s.width = s.height = 8;
    s.lights.push_back({Point3(0, 10, 0), 1.0});
    Material mirror = matte(Color(0.0));
    mirror.reflectivity = 1.0;
    s.primitives.push_back(std::make_unique<Plane>(Point3(0, 0, 0), Vec3(0, 1, 0), mirror));
    s.primitives.push_back(std::make_unique<Sphere>(Point3(1, 1, 0), 0.5, matte(Color(1, 0, 0), Color(1, 0, 0))));
    s.ambientIntensity = 1.0;
    s.prepare();

    // Comes down at 45 degrees, bounces off the mirror at the origin and
    // goes up at 45 degrees into the sphere.
    const Ray slantedDown{Point3(-1, 1, 0), normalize(Vec3(1, -1, 0))};
    RenderOptions o;
    const Color seen = traceRay(s, slantedDown, o);
    CHECK(seen.x > 0.9);
    CHECK_NEAR(seen.y, 0.0, 1e-12);

    o.maxDepth = 0;  // reflections off: the mirror is black
    CHECK_VEC_NEAR(traceRay(s, slantedDown, o), Color(0.0), 1e-12);
}

TEST(two_lights_add_up) {
    Scene s = floorScene(Point3(0, 1, 0));
    s.lights.push_back({Point3(0, 2, 0), 0.5});
    s.prepare();
    RenderOptions o;
    CHECK_NEAR(traceRay(s, downAt(0, 0), o).x, 0.1 + 1.0 + 0.5, 1e-9);
}

TEST(anti_aliasing_softens_edges) {
    // A one-pixel image whose left half is covered by a white triangle. One
    // ray through the center can only say "all" or "nothing"; a 4x4 grid of
    // rays sees that exactly half the pixel is covered.
    Scene s;
    s.width = 1;
    s.height = 1;
    s.camera = {Point3(0, 0, 1), Point3(-0.5, -0.5, 0), Vec3(1, 0, 0), Vec3(0, 1, 0)};
    s.ambientIntensity = 1.0;
    s.primitives.push_back(std::make_unique<Triangle>(Point3(-10, -10, 0), Point3(0, -10, 0), Point3(0, 10, 0),
                                                      matte(Color(0.0), Color(1.0))));
    s.prepare();
    RenderOptions o;
    o.samplesPerAxis = 4;
    const Image img = render(s, o);
    CHECK_NEAR(img.at(0, 0).x, 0.5, 1e-12);  // half the samples hit
}

TEST(depth_mode_orders_by_distance) {
    Scene s;
    s.width = 2;
    s.height = 1;
    s.camera = {Point3(0, 0, 0), Point3(-1, -0.5, -1), Vec3(2, 0, 0), Vec3(0, 1, 0)};
    s.primitives.push_back(std::make_unique<Sphere>(Point3(-1, 0, -3), 0.8, Material{}));  // near, left
    s.primitives.push_back(std::make_unique<Sphere>(Point3(4, 0, -12), 3.0, Material{}));  // far, right
    s.prepare();
    RenderOptions o;
    o.mode = RenderMode::Depth;
    const Image img = render(s, o);
    CHECK_NEAR(img.at(0, 0).x, 1.0, 1e-12);  // nearest is white
    CHECK(img.at(1, 0).x > 0.1 && img.at(1, 0).x < 0.5);
}

TEST(gamma_encodes_the_finished_image) {
    // A one-pixel view of a wall lit only by ambient light of 0.25. With
    // gamma 2 the pixel holds 0.25^(1/2) = 0.5; the debugging views are not
    // colors and are left alone.
    Scene s;
    s.width = s.height = 1;
    s.camera = {Point3(0, 0, 1), Point3(-0.5, -0.5, 0), Vec3(1, 0, 0), Vec3(0, 1, 0)};
    s.ambientIntensity = 0.25;
    s.gamma = 2.0;
    s.primitives.push_back(std::make_unique<Plane>(Point3(0, 0, -1), Vec3(0, 0, 1), matte(Color(0.0), Color(1.0))));
    s.prepare();
    RenderOptions o;
    CHECK_NEAR(render(s, o).at(0, 0).x, 0.5, 1e-12);
    o.mode = RenderMode::Normals;
    CHECK_NEAR(render(s, o).at(0, 0).z, 1.0, 1e-12);  // normal (0, 0, 1) -> blue 1, not encoded
}

namespace {

Material glass(double refractiveIndex, const Color& tint = Color(1.0)) {
    Material m = matte(tint);
    m.transparency = 1.0;
    m.refractiveIndex = refractiveIndex;
    return m;
}

/// A wall at z = 0 that glows red for x < 0 and green for x > 0 (ambient
/// light only), for looking at through glass.
Scene splitWall() {
    Scene s;
    s.ambientIntensity = 1.0;
    s.primitives.push_back(std::make_unique<Rectangle>(Point3(-5, 0, 0), 10.0, 10.0, Vec3(90, 0, 0),
                                                       matte(Color(0.0), Color(1, 0, 0))));
    s.primitives.push_back(std::make_unique<Rectangle>(Point3(5, 0, 0), 10.0, 10.0, Vec3(90, 0, 0),
                                                       matte(Color(0.0), Color(0, 1, 0))));
    return s;
}

}  // namespace

TEST(glass_ball_loses_four_percent_at_each_surface) {
    // Head on, glass of index 1.5 reflects ((1.5 - 1) / (1.5 + 1))^2 = 4% at
    // each surface, going in and coming out, and lets the rest through
    // unbent. So the wall behind is seen at 0.96^2 of its brightness, tinted
    // by the glass. Light reflected off the back surface and then off the
    // front one heads for the wall again: another 0.04^2 of that. (Bouncing
    // around more needs more than the 5 bounces allowed.)
    Scene s = splitWall();
    s.primitives.push_back(std::make_unique<Sphere>(Point3(2, 0, 3), 1.0, glass(1.5, Color(1, 0.5, 1))));
    s.prepare();
    RenderOptions o;
    const Color seen = traceRay(s, Ray{Point3(2, 0, 10), Vec3(0, 0, -1)}, o);
    CHECK_NEAR(seen.y, 0.96 * 0.96 * 0.5 * (1 + 0.04 * 0.04), 1e-9);
    CHECK_NEAR(seen.x, 0.0, 1e-12);
}

TEST(glass_slab_bends_light_and_a_pane_does_not) {
    // A ray slanting down to the right reaches the wall at x = 0.05, on the
    // green side. A slab of glass 1 thick on the way bends it toward the
    // slab's normal while inside: by Snell's law it then moves sideways
    // 0.195 per unit of depth instead of 0.3, and lands at x = -0.055, on
    // the red side. A pane (a flat rectangle) is a thin sheet and doesn't
    // bend it.
    const Vec3 d = normalize(Vec3(0.3, 0, -1));
    const Ray ray{Point3(0.05 - 0.3 * 5, 0, 5), d};
    RenderOptions o;

    Scene slab = splitWall();
    slab.primitives.push_back(std::make_unique<Box>(Point3(0, 0, 1.5), Vec3(10, 10, 1), Vec3(0), glass(1.5)));
    slab.prepare();
    const Color throughSlab = traceRay(slab, ray, o);
    CHECK(throughSlab.x > 0.8 && throughSlab.y < 0.1);

    Scene pane = splitWall();
    pane.primitives.push_back(std::make_unique<Rectangle>(Point3(0, 0, 1.5), 10.0, 10.0, Vec3(90, 0, 0), glass(1.5)));
    pane.prepare();
    const Color throughPane = traceRay(pane, ray, o);
    CHECK(throughPane.y > 0.8 && throughPane.x < 0.1);
}

TEST(clear_glass_with_index_one_casts_no_shadow) {
    // Glass that bends nothing reflects nothing (Fresnel gives 0 when both
    // sides have the same index), so all the light gets through it.
    Scene s = floorScene(Point3(0, 10, 0));
    s.primitives.push_back(std::make_unique<Sphere>(Point3(0, 5, 0), 1.0, glass(1.0)));
    s.prepare();
    RenderOptions o;
    CHECK_NEAR(traceRay(s, Ray{Point3(0, 0.5, 0), Vec3(0, -1, 0)}, o).x, 1.1, 1e-9);
}

TEST(soft_shadow_edges_are_partly_lit) {
    // A ball 1 across, 5 above the floor, under a light 10 up. With a point
    // light the floor 0.5 from the center line is in full shadow, and 1.6
    // away it is fully lit. A light of radius 1.5 is partly hidden from both:
    // they get some, but not all, of its light.
    auto brightness = [](double lightRadius, double x) {
        Scene s = floorScene(Point3(0, 10, 0));
        s.lights[0].radius = lightRadius;
        s.primitives.push_back(std::make_unique<Sphere>(Point3(0, 5, 0), 0.5, matte(Color(1.0))));
        s.prepare();
        RenderOptions o;
        Random random(1);
        return traceRay(s, downAt(x, 0), o, 0, nullptr, &random).x - 0.1;  // without the ambient light
    };
    CHECK_NEAR(brightness(0.0, 0.5), 0.0, 1e-12);
    CHECK(brightness(0.0, 1.6) > 0.98);
    const double inside = brightness(1.5, 0.5), outside = brightness(1.5, 1.6);
    CHECK(inside > 0.05 && inside < outside && outside < 0.95);
}

TEST(render_requires_prepare) {
    Scene s = floorScene(Point3(0, 1, 0));
    CHECK_THROWS(render(s, RenderOptions{}), std::logic_error);
}

TEST(render_is_deterministic_across_threads_and_bvh) {
    // Threading and the BVH are optimizations: the image must not change.
    for (const char* name : {"bench/cube_of_spheres.txt", "tutorial/10_tunnel.txt", "tutorial/13_ellipsoids.txt",
                             "tutorial/20_glass.txt"}) {
        const Image reference = renderFile(kInputDir + name, 48, /*useBVH=*/false, /*threads=*/1);
        CHECK_EQ(meanDifference(reference, renderFile(kInputDir + name, 48, true, 1)), 0.0);
        CHECK_EQ(meanDifference(reference, renderFile(kInputDir + name, 48, true, 7)), 0.0);
    }
}

TEST(identity_transform_changes_nothing) {
    Scene original = loadScene(kInputDir + "gallery/reflections.txt");
    Scene copy = original.transformed(Similarity{});
    CHECK_EQ(meanDifference(renderScene(original, 64, 64), renderScene(copy, 64, 64)), 0.0);
}

TEST(moving_the_whole_scene_does_not_change_the_image) {
    // Rotate, scale and move the camera, the lights and every object of each
    // sample scene together. The camera's view of the scene is unchanged, so
    // the image must be too: an end-to-end check of the camera, every
    // intersection routine, the lighting and the BVH (whose boxes are
    // axis-aligned, so rotating the scene rebuilds a completely different
    // tree). Code that quietly assumes the camera looks down an axis, or
    // that coordinates are small, fails here.
    //
    // It cannot catch bugs that rotate along with the scene -- a wrong but
    // rotation-friendly normal gives the same wrong image both times. The
    // unit tests with hand-computed answers cover those.
    //
    // Why 96 x 80 and not a square image: when a ray runs exactly along an
    // edge shared by two triangles, rounding decides which one it hits, and
    // that changes with the coordinates. tutorial/10_tunnel.txt has shared
    // edges along the screen's diagonals, which pass exactly through pixel centers in a
    // square image -- hundreds of coin flips. At 96 x 80 no pixel center lies
    // on either diagonal, and across 30 random trials of every sample scene
    // not one pixel differed. The 0.1% allowance is only headroom for compilers that round
    // slightly differently.
    std::mt19937 rng(2026);
    for (const std::string& path : rt::test::sampleScenePaths()) {
        Scene original = loadScene(path);
        const Image reference = renderScene(original, 96, 80);
        for (int trial = 0; trial < 3; ++trial) {
            const Similarity t = randomSimilarity(rng);
            Scene moved = original.transformed(t);
            const double fraction = fractionOfPixelsDiffering(reference, renderScene(moved, 96, 80), 8);
            if (!(fraction <= 0.001)) {
                std::cerr << "    " << path << " (trial " << trial << ", scale " << t.scale << "): "
                          << fraction * 100 << "% of pixels differ\n";
            }
            CHECK(fraction <= 0.001);
        }
    }
}

TEST(sample_scenes_render_without_nan) {
    for (const std::string& path : rt::test::sampleScenePaths()) {
        const Image img = renderFile(path, 32);
        bool finite = true;
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x) finite &= isFinite(img.at(x, y));
        CHECK(finite);
    }
}
