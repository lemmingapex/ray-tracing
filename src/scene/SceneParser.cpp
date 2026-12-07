#include "scene/SceneParser.h"

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <sstream>
#include <vector>

#include "geometry/Box.h"
#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/Ellipsoid.h"
#include "geometry/Plane.h"
#include "geometry/Sphere.h"
#include "geometry/Torus.h"
#include "geometry/Triangle.h"

namespace rt {

ParseError::ParseError(const std::string& source, int line, const std::string& message)
    : std::runtime_error(source + (line > 0 ? ":" + std::to_string(line) : std::string()) + ": " + message),
      line_(line) {}

namespace {

constexpr int kMaxResolution = 16384;

/// Splits the input into whitespace-separated tokens, remembering the line
/// each came from (for error messages). '#' starts a comment.
class TokenStream {
public:
    TokenStream(std::istream& in, std::string source) : source_(std::move(source)) {
        std::string text;
        int lineNumber = 0;
        while (std::getline(in, text)) {
            ++lineNumber;
            if (auto hash = text.find('#'); hash != std::string::npos) text.erase(hash);
            std::istringstream words(text);
            std::string word;
            while (words >> word) tokens_.push_back({word, lineNumber});
        }
        lastLine_ = lineNumber > 0 ? lineNumber : 1;
    }

    bool atEnd() const { return pos_ >= tokens_.size(); }

    /// Line of the most recently consumed token.
    int line() const { return pos_ > 0 ? tokens_[pos_ - 1].line : 1; }

    [[noreturn]] void fail(int line, const std::string& message) const {
        throw ParseError(source_, line, message);
    }

    std::string word(const std::string& what) { return next(what).text; }

    double number(const std::string& what) {
        const Token& t = next(what);
        double value = 0.0;
        if (!toDouble(t.text, value)) fail(t.line, "expected " + what + " (a number), found '" + t.text + "'");
        return value;
    }

    int integer(const std::string& what) {
        const Token& t = next(what);
        char* end = nullptr;
        errno = 0;
        const long value = std::strtol(t.text.c_str(), &end, 10);
        if (errno != 0 || end == t.text.c_str() || *end != '\0' || value < std::numeric_limits<int>::min() ||
            value > std::numeric_limits<int>::max()) {
            fail(t.line, "expected " + what + " (a whole number), found '" + t.text + "'");
        }
        return static_cast<int>(value);
    }

    Vec3 vec3(const std::string& what) {
        const double x = number(what + " x");
        const double y = number(what + " y");
        const double z = number(what + " z");
        return {x, y, z};
    }

    /// True if the next token is a number on the same line as the last one.
    /// This is how optional trailing values (like reflectivity) are detected.
    bool numberFollowsOnSameLine() const {
        if (atEnd() || pos_ == 0) return false;
        double ignored;
        return tokens_[pos_].line == tokens_[pos_ - 1].line && toDouble(tokens_[pos_].text, ignored);
    }

    int peekLine() const { return tokens_[pos_].line; }

    static bool isNumber(const std::string& text, double& value) { return toDouble(text, value); }

private:
    struct Token {
        std::string text;
        int line;
    };

    const Token& next(const std::string& what) {
        if (atEnd()) fail(lastLine_, "unexpected end of file: expected " + what);
        return tokens_[pos_++];
    }

    static bool toDouble(const std::string& text, double& value) {
        char* end = nullptr;
        errno = 0;
        value = std::strtod(text.c_str(), &end);
        return errno == 0 && end != text.c_str() && *end == '\0' && std::isfinite(value);
    }

    std::string source_;
    std::vector<Token> tokens_;
    std::size_t pos_ = 0;
    int lastLine_ = 1;
};

double positive(TokenStream& in, const std::string& what) {
    const double v = in.number(what);
    if (!(v > 0.0)) in.fail(in.line(), what + " must be greater than 0, got " + std::to_string(v));
    return v;
}

double nonNegative(TokenStream& in, const std::string& what) {
    const double v = in.number(what);
    if (v < 0.0) in.fail(in.line(), what + " must not be negative, got " + std::to_string(v));
    return v;
}

Color color(TokenStream& in, const std::string& what) {
    const double r = nonNegative(in, what + " red");
    const double g = nonNegative(in, what + " green");
    const double b = nonNegative(in, what + " blue");
    return {r, g, b};
}

//   kd_r kd_g kd_b  ka_r ka_g ka_b  ks  n  [reflectivity]
Material material(TokenStream& in) {
    Material m;
    m.diffuse = color(in, "diffuse");
    m.ambient = color(in, "ambient");
    m.specular = nonNegative(in, "specular coefficient");
    m.shininess = nonNegative(in, "specular exponent");
    // Reflectivity is optional: a 9th value, only if it is on the same line.
    if (in.numberFollowsOnSameLine()) {
        m.reflectivity = in.number("reflectivity");
        if (m.reflectivity < 0.0 || m.reflectivity > 1.0) {
            in.fail(in.line(), "reflectivity must be between 0 and 1, got " + std::to_string(m.reflectivity));
        }
    }
    return m;
}

/// Reports a word that is not a record name, with a hint at the likely cause.
[[noreturn]] void unknownRecord(const TokenStream& in, int line, const std::string& name) {
    static const char* const kNames[] = {"resolution", "eye",      "screen",   "ambient", "light",
                                         "sphere",     "triangle", "ellipsoid", "plane",  "torus",
                                         "cylinder",   "cone",     "box"};
    double ignored = 0.0;
    if (TokenStream::isNumber(name, ignored)) {
        in.fail(line, "expected a record name, found the number '" + name +
                          "'; does the record before it have too many values?");
    }
    std::string lower = name;
    for (char& ch : lower) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    std::string list;
    for (const char* known : kNames) {
        if (lower == known) in.fail(line, "record names are lowercase: write '" + lower + "', not '" + name + "'");
        list += list.empty() ? known : std::string(", ") + known;
    }
    in.fail(line, "unknown record '" + name + "' (expected one of: " + list + ")");
}

}  // namespace

Scene parseScene(std::istream& input, const std::string& sourceName) {
    TokenStream in(input, sourceName);
    Scene scene;

    // The line each one-per-scene record was found on; 0 = not seen yet.
    int resolutionLine = 0, eyeLine = 0, screenLine = 0, ambientLine = 0;
    auto once = [&](int& seenOn, const std::string& name, int line) {
        if (seenOn > 0) {
            in.fail(line, "'" + name + "' appears twice (first on line " + std::to_string(seenOn) + ")");
        }
        seenOn = line;
    };

    // Every record starts with its name, and records may come in any order.
    while (!in.atEnd()) {
        const int line = in.peekLine();
        const std::string name = in.word("a record name");

        if (name == "resolution") {
            once(resolutionLine, name, line);
            scene.width = in.integer("image width");
            scene.height = in.integer("image height");
            if (scene.width < 1 || scene.height < 1 || scene.width > kMaxResolution ||
                scene.height > kMaxResolution) {
                in.fail(in.line(), "resolution must be between 1 and " + std::to_string(kMaxResolution) + ", got " +
                                       std::to_string(scene.width) + " x " + std::to_string(scene.height));
            }
        } else if (name == "eye") {
            once(eyeLine, name, line);
            scene.camera.eye = in.vec3("eye position");
        } else if (name == "screen") {
            once(screenLine, name, line);
            scene.camera.lowerLeft = in.vec3("screen lower-left corner");
            scene.camera.horizontal = in.vec3("screen horizontal edge");
            scene.camera.vertical = in.vec3("screen vertical edge");
            if (lengthSquared(cross(scene.camera.horizontal, scene.camera.vertical)) == 0.0) {
                in.fail(in.line(), "screen edges must be non-zero and not parallel");
            }
        } else if (name == "ambient") {
            once(ambientLine, name, line);
            scene.ambientIntensity = nonNegative(in, "ambient light intensity");
        } else if (name == "light") {
            PointLight light;
            light.position = in.vec3("light position");
            light.intensity = nonNegative(in, "light intensity");
            scene.lights.push_back(light);
        } else if (name == "sphere") {
            const Point3 center = in.vec3("sphere center");
            const double radius = positive(in, "sphere radius");
            scene.primitives.push_back(std::make_unique<Sphere>(center, radius, material(in)));
        } else if (name == "triangle") {
            const Point3 a = in.vec3("triangle vertex 1");
            const Point3 b = in.vec3("triangle vertex 2");
            const Point3 c = in.vec3("triangle vertex 3");
            scene.primitives.push_back(std::make_unique<Triangle>(a, b, c, material(in)));
        } else if (name == "ellipsoid") {
            const Point3 center = in.vec3("ellipsoid center");
            const double ax = positive(in, "ellipsoid semi-axis x");
            const double ay = positive(in, "ellipsoid semi-axis y");
            const double az = positive(in, "ellipsoid semi-axis z");
            const double theta = in.number("ellipsoid rotation theta (degrees)");
            const double phi = in.number("ellipsoid rotation phi (degrees)");
            scene.primitives.push_back(
                std::make_unique<Ellipsoid>(center, Vec3(ax, ay, az), theta, phi, material(in)));
        } else if (name == "plane") {
            const Point3 point = in.vec3("plane point");
            const Vec3 normal = in.vec3("plane normal");
            if (lengthSquared(normal) == 0.0) in.fail(in.line(), "plane normal must not be zero");
            scene.primitives.push_back(std::make_unique<Plane>(point, normal, material(in)));
        } else if (name == "torus") {
            const Point3 center = in.vec3("torus center");
            const Vec3 axis = in.vec3("torus axis");
            if (lengthSquared(axis) == 0.0) in.fail(in.line(), "torus axis must not be zero");
            const double major = positive(in, "torus major radius");
            const double minor = positive(in, "torus minor radius");
            if (minor >= major) {
                in.fail(in.line(), "torus minor radius (" + std::to_string(minor) +
                                       ") must be smaller than its major radius (" + std::to_string(major) + ")");
            }
            scene.primitives.push_back(std::make_unique<Torus>(center, axis, major, minor, material(in)));
        } else if (name == "cylinder") {
            const Point3 base = in.vec3("cylinder base center");
            const Point3 top = in.vec3("cylinder top center");
            if (lengthSquared(top - base) == 0.0) in.fail(in.line(), "cylinder base and top must differ");
            const double radius = positive(in, "cylinder radius");
            scene.primitives.push_back(std::make_unique<Cylinder>(base, top, radius, material(in)));
        } else if (name == "cone") {
            const Point3 base = in.vec3("cone base center");
            const Point3 apex = in.vec3("cone apex");
            if (lengthSquared(apex - base) == 0.0) in.fail(in.line(), "cone base and apex must differ");
            const double radius = positive(in, "cone base radius");
            scene.primitives.push_back(std::make_unique<Cone>(base, apex, radius, material(in)));
        } else if (name == "box") {
            const Point3 a = in.vec3("box corner 1");
            const Point3 b = in.vec3("box corner 2");
            if (a.x == b.x || a.y == b.y || a.z == b.z) {
                in.fail(in.line(), "box corners must differ in x, y and z");
            }
            scene.primitives.push_back(std::make_unique<Box>(a, b, material(in)));
        } else {
            unknownRecord(in, line, name);
        }
    }

    // The camera and image size have no sensible defaults.
    if (resolutionLine == 0) in.fail(0, "missing 'resolution' (the image size)");
    if (eyeLine == 0) in.fail(0, "missing 'eye' (where the camera is)");
    if (screenLine == 0) in.fail(0, "missing 'screen' (the rectangle the camera looks through)");
    return scene;
}

Scene loadScene(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw ParseError(path, 0, "cannot open file");
    return parseScene(file, path);
}

}  // namespace rt
