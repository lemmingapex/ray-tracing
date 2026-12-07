#include <sstream>
#include <string>

#include "geometry/AABB.h"
#include "scene/SceneParser.h"
#include "test.h"

using namespace rt;

namespace {

// The five lines every test scene starts with; records begin on line 6.
const char* kHeader =
    "resolution 64 48\n"
    "eye 0 0 10\n"
    "screen -1 -1 0  2 0 0  0 2 0\n"
    "ambient 0.2\n"
    "light 5 5 5 0.8\n";

Scene parse(const std::string& text) {
    std::istringstream in(text);
    return parseScene(in, "test.txt");
}

/// Parses `text`, expecting a ParseError at `line` whose message contains `fragment`.
void expectError(const std::string& text, int line, const std::string& fragment) {
    try {
        parse(text);
        CHECK(!"expected a ParseError");
    } catch (const ParseError& e) {
        CHECK_EQ(e.line(), line);
        const std::string what = e.what();
        if (what.find(fragment) == std::string::npos) {
            std::cerr << "    message was: " << what << "\n";
            CHECK(what.find(fragment) != std::string::npos);
        }
    }
}

}  // namespace

TEST(parser_reads_basic_format) {
    const Scene s = parse(std::string(kHeader) +
                          "sphere\n"
                          "1 2 3 0.5\n"
                          ".4 0 0 .2 0 0 .4 100\n"
                          "triangle\n"
                          "0 0 0\n"
                          "1 0 0\n"
                          "0 1 0\n"
                          "0 1 0 0 0.5 0 0 1\n");
    CHECK_EQ(s.width, 64);
    CHECK_EQ(s.height, 48);
    CHECK_VEC_NEAR(s.camera.eye, Point3(0, 0, 10), 0);
    CHECK_VEC_NEAR(s.camera.lowerLeft, Point3(-1, -1, 0), 0);
    CHECK_VEC_NEAR(s.camera.horizontal, Vec3(2, 0, 0), 0);
    CHECK_VEC_NEAR(s.camera.vertical, Vec3(0, 2, 0), 0);
    CHECK_EQ(s.lights.size(), 1u);
    CHECK_VEC_NEAR(s.lights[0].position, Point3(5, 5, 5), 0);
    CHECK_NEAR(s.lights[0].intensity, 0.8, 0);
    CHECK_NEAR(s.ambientIntensity, 0.2, 0);
    CHECK_EQ(s.primitives.size(), 2u);

    const Material& m = s.primitives[0]->material();
    CHECK_VEC_NEAR(m.diffuse, Color(0.4, 0, 0), 0);
    CHECK_VEC_NEAR(m.ambient, Color(0.2, 0, 0), 0);
    CHECK_NEAR(m.specular, 0.4, 0);
    CHECK_NEAR(m.shininess, 100, 0);
    CHECK_NEAR(m.reflectivity, 0, 0);
}

TEST(parser_records_come_in_any_order) {
    // Shapes and lights may come before the camera, and ambient is optional.
    const Scene s = parse("light 1 2 3 0.5\n"
                          "sphere 0 0 0 1  1 1 1 0 0 0 0 1\n"
                          "screen -1 -1 0  2 0 0  0 2 0\n"
                          "light 4 5 6 0.25\n"
                          "eye 0 0 10\n"
                          "resolution 8 6\n");
    CHECK_EQ(s.width, 8);
    CHECK_EQ(s.primitives.size(), 1u);
    CHECK_EQ(s.lights.size(), 2u);
    CHECK_NEAR(s.lights[1].intensity, 0.25, 0);  // lights keep their order
    CHECK_NEAR(s.ambientIntensity, 0.0, 0);
}

TEST(parser_layout_is_free_form_except_optional_values) {
    // Values may be split across lines arbitrarily...
    const Scene s = parse(std::string(kHeader) + "ellipsoid 0 0 0\n1 2 3 45\n 10 0 1 0 0\n0 1 0\n0.5\n10\n");
    CHECK_EQ(s.primitives.size(), 1u);
    // ...and since the 9th material value is only read from the same line as
    // the 8th, a value on the next line is never mistaken for it.
    CHECK_NEAR(s.primitives[0]->material().reflectivity, 0.0, 0);
}

TEST(parser_reads_gamma_soft_lights_and_glass) {
    const Scene s = parse(std::string(kHeader) +
                          "gamma 2.2\n"
                          "light 0 9 0  0.5  0.75\n"
                          "sphere 0 0 0 1\n"
                          "1 1 1  0 0 0  0.5 200  0 0.9 1.5\n"
                          "sphere 0 0 3 1\n"
                          "1 1 1  0 0 0  0.5 200  0.25\n");
    CHECK_NEAR(s.gamma, 2.2, 0);
    CHECK_NEAR(s.lights[0].radius, 0.0, 0);  // the header's light is a point
    CHECK_NEAR(s.lights[1].intensity, 0.5, 0);
    CHECK_NEAR(s.lights[1].radius, 0.75, 0);
    const Material& glass = s.primitives[0]->material();
    CHECK_NEAR(glass.reflectivity, 0.0, 0);
    CHECK_NEAR(glass.transparency, 0.9, 0);
    CHECK_NEAR(glass.refractiveIndex, 1.5, 0);
    const Material& mirror = s.primitives[1]->material();
    CHECK_NEAR(mirror.reflectivity, 0.25, 0);
    CHECK_NEAR(mirror.transparency, 0.0, 0);
    CHECK_NEAR(mirror.refractiveIndex, 1.0, 0);
    // Without a gamma record, the values are written as they are.
    CHECK_NEAR(parse(kHeader).gamma, 1.0, 0);
}

TEST(parser_comments_planes_lights_and_reflectivity) {
    const Scene s = parse(std::string(kHeader) +
                          "# a comment line\n"
                          "sphere 0 0 0 1\n"
                          "1 1 1 0 0 0 0.5 20 0.75   # reflective\n"
                          "plane 0 -1 0  0 1 0\n"
                          "0.5 0.5 0.5 0.1 0.1 0.1 0 1\n"
                          "light -5 5 5 0.3\n"
                          "light 0 10 0 0.1\n");
    CHECK_EQ(s.primitives.size(), 2u);
    CHECK_EQ(s.lights.size(), 3u);
    CHECK_NEAR(s.primitives[0]->material().reflectivity, 0.75, 0);
    CHECK(!s.primitives[1]->isBounded());
    CHECK_NEAR(s.lights[2].intensity, 0.1, 0);
}

TEST(parser_reads_shape_words) {
    const Scene s = parse(std::string(kHeader) +
                          "torus     0 0 0  0 1 0  2 0.5     1 1 1 0 0 0 0 1\n"
                          "cylinder  0 0 0  0 2 0  1         1 1 1 0 0 0 0 1\n"
                          "cone      0 0 0  0 2 0  1         1 1 1 0 0 0 0 1\n"
                          "box       0.5 1 1.5  1 2 3  0 0 0  1 1 1 0 0 0 0 1 0.5\n"
                          "sphere    0 0 0  1                1 1 1 0 0 0 0 1\n"
                          "plane     0 0 0  0 1 0            1 1 1 0 0 0 0 1\n"
                          "light     0 9 0  0.4\n"
                          "disk      0 1 0  0 1 0  2         1 1 1 0 0 0 0 1\n"
                          "rectangle 0 0 0  4 2  0 0 0       1 1 1 0 0 0 0 1\n"
                          "capsule   0 0 0  0 2 0  0.5       1 1 1 0 0 0 0 1\n"
                          "ellipsoid 0 0 0  3 1 1  0 90 0    1 1 1 0 0 0 0 1\n");
    CHECK_EQ(s.primitives.size(), 10u);
    CHECK_EQ(s.lights.size(), 2u);
    CHECK_NEAR(s.primitives[3]->material().reflectivity, 0.5, 0);
    // The box's center and size come through: it spans (0,0,0)-(1,2,3).
    const AABB box = s.primitives[3]->bounds();
    CHECK_VEC_NEAR(box.lo, Point3(0, 0, 0), 1e-12);
    CHECK_VEC_NEAR(box.hi, Point3(1, 2, 3), 1e-12);
    const AABB rectangle = s.primitives[7]->bounds();  // 4 along x, 2 along z
    CHECK_VEC_NEAR(rectangle.hi, Point3(2, 0, 1), 1e-12);
    const AABB capsule = s.primitives[8]->bounds();
    CHECK_VEC_NEAR(capsule.hi, Point3(0.5, 2.5, 0.5), 1e-12);
    const AABB ellipsoid = s.primitives[9]->bounds();  // turned 90 about y: long along z
    CHECK_VEC_NEAR(ellipsoid.hi, Point3(1, 1, 3), 1e-12);
}

TEST(parser_rejects_invalid_shapes) {
    const std::string m = " 1 1 1 0 0 0 0 1\n";
    expectError(std::string(kHeader) + "torus 0 0 0 0 0 1 1 1" + m, 6, "must be smaller than its major radius");
    expectError(std::string(kHeader) + "torus 0 0 0 0 0 0 2 1" + m, 6, "torus axis must not be zero");
    expectError(std::string(kHeader) + "torus 0 0 0 0 0 1 2 0" + m, 6, "torus minor radius must be greater than 0");
    expectError(std::string(kHeader) + "cylinder 1 1 1 1 1 1 1" + m, 6, "cylinder base and top must differ");
    expectError(std::string(kHeader) + "cone 0 0 0 0 1 0 -1" + m, 6, "cone base radius must be greater than 0");
    expectError(std::string(kHeader) + "box 0 0 0 1 0 1 0 0 0" + m, 6, "box height (y) must be greater than 0");
    expectError(std::string(kHeader) + "disk 0 0 0 0 0 0 1" + m, 6, "disk normal must not be zero");
    expectError(std::string(kHeader) + "rectangle 0 0 0 1 -1 0 0 0" + m, 6, "rectangle depth (z) must be greater than 0");
    expectError(std::string(kHeader) + "capsule 1 2 3 1 2 3 1" + m, 6, "capsule ends must differ");
}

TEST(parser_error_unknown_record) {
    // Skipping an unknown record would leave the parser reading the rest of
    // the file out of step, so it stops with a useful message instead.
    expectError(std::string(kHeader) + "donut 0 0 0 1\n", 6, "unknown record 'donut' (expected one of: resolution,");
    expectError(std::string(kHeader) + "Sphere 0 0 0 1\n", 6, "record names are lowercase: write 'sphere'");
    // A stray number where a record should start usually means the record
    // before it has one value too many.
    expectError(std::string(kHeader) + "sphere 0 0 0 1\n1 1 1 1 1 1 1 1\n7\n", 8,
                "found the number '7'; does the record before it have too many values?");
}

TEST(parser_error_missing_or_repeated_records) {
    const std::string eyeAndScreen = "eye 0 0 10\nscreen -1 -1 0  2 0 0  0 2 0\n";
    expectError(eyeAndScreen, 0, "missing 'resolution'");
    expectError("resolution 8 6\nscreen -1 -1 0  2 0 0  0 2 0\n", 0, "missing 'eye'");
    expectError("resolution 8 6\neye 0 0 10\n", 0, "missing 'screen'");
    expectError("", 0, "missing 'resolution'");
    expectError(std::string(kHeader) + "eye 1 1 1\n", 6, "'eye' appears twice (first on line 2)");
    expectError(std::string(kHeader) + "ambient 0.5\n", 6, "'ambient' appears twice (first on line 4)");
}

TEST(parser_error_bad_number) {
    expectError(std::string(kHeader) + "sphere\n0 0 0 abc\n", 7, "expected sphere radius");
}

TEST(parser_error_truncated_record) {
    expectError(std::string(kHeader) + "sphere 0 0 0 1\n1 1 1\n", 7, "unexpected end of file");
}

TEST(parser_error_invalid_values) {
    expectError("resolution 0 10\n", 1, "resolution must be between");
    expectError("resolution 1.5 2\n", 1, "whole number");
    expectError("resolution 10 10\neye 0 0 0\nscreen 0 0 0  1 0 0  2 0 0\n", 3, "not parallel");
    expectError(std::string(kHeader) + "sphere 0 0 0 0\n", 6, "sphere radius must be greater than 0");
    // A negative radius would still "work" (the math only uses r^2), so it
    // must be rejected explicitly.
    expectError(std::string(kHeader) + "sphere 0 0 0 -2\n", 6, "sphere radius must be greater than 0");
    expectError(std::string(kHeader) + "ellipsoid 0 0 0 1 -1 1 0 0 0\n", 6, "ellipsoid radius y must be greater than 0");
    expectError(std::string(kHeader) + "sphere 0 0 0 1\n1 1 1 1 1 1 1 1 1.5\n", 7, "reflectivity must be between 0 and 1");
    expectError(std::string(kHeader) + "plane 0 0 0 0 0 0\n", 6, "plane normal must not be zero");
    expectError(std::string(kHeader) + "light 0 0 0 -1\n", 6, "light intensity must not be negative");
    expectError(std::string(kHeader) + "light 0 0 0 1 -1\n", 6, "light radius must not be negative");
    expectError(std::string(kHeader) + "gamma 0\n", 6, "gamma must be greater than 0");
    expectError(std::string(kHeader) + "gamma 2.2\ngamma 2.2\n", 7, "'gamma' appears twice");
    const std::string sphere = std::string(kHeader) + "sphere 0 0 0 1\n1 1 1 1 1 1 1 1 ";
    expectError(sphere + "0 1.5 1.5\n", 7, "transparency must be between 0 and 1");
    expectError(sphere + "0 0.5\n", 7, "transparency must be followed by a refractive index on the same line");
    expectError(sphere + "0 0.5 0\n", 7, "refractive index must be greater than 0");
}

TEST(load_missing_file) {
    CHECK_THROWS(loadScene("/definitely/not/a/real/file.txt"), ParseError);
}

TEST(all_sample_scenes_parse) {
    const auto paths = rt::test::sampleScenePaths();
    CHECK(paths.size() >= 22);
    for (const auto& path : paths) CHECK(!loadScene(path).primitives.empty());
}
