// Step 10: triangles.
//
// Triangles are the building block of most 3D models: with enough of them
// you can approximate any surface. This step adds a Triangle shape, using the
// Möller–Trumbore intersection test, and builds a pyramid out of four of them.
// It is the finished tutorial ray tracer: spheres, planes and triangles,
// Phong lighting from several lights, shadows, reflections and anti-aliasing.
//
// Chapter: docs/build-your-own/10-triangles.md
// Build:   c++ -std=c++17 -O2 -o step10 10_triangles.cpp
// Run:     ./step10 [output.png]

#include "png.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ------------------------------------------------------------------ vectors

// A point, a direction or a color: three numbers. For colors x, y and z hold
// red, green and blue.
struct Vec3 {
    double x = 0, y = 0, z = 0;
};

Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
Vec3 operator*(Vec3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
Vec3 operator/(Vec3 a, double s) { return {a.x / s, a.y / s, a.z / s}; }
double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double length(Vec3 a) { return std::sqrt(dot(a, a)); }
Vec3 normalize(Vec3 a) { return a / length(a); }

using Point = Vec3;
using Color = Vec3;

const double kInfinity = std::numeric_limits<double>::infinity();

// How far to lift a new ray off the surface it starts on. Rounding errors
// put a computed hit point a hair above or below the true surface; a ray
// starting below it would hit the surface it is leaving.
const double kEpsilon = 1e-6;

// The most times a ray may bounce between mirrors.
const int kMaxDepth = 5;

// Each pixel is split into a kSamples × kSamples grid, one ray per cell.
const int kSamples = 3;

// --------------------------------------------------------------------- rays

// A ray starts at `origin` and heads along `direction`. The point at
// distance parameter t is origin + t * direction; t > 0 is in front.
struct Ray {
    Point origin;
    Vec3 direction;

    Point at(double t) const { return origin + direction * t; }
};

// ------------------------------------------------------------------- camera

// The eye looks through a rectangle, the screen. `lowerLeft` is the screen's
// bottom-left corner, `horizontal` runs along its bottom edge and `vertical`
// up its left edge.
struct Camera {
    Point eye;
    Point lowerLeft;
    Vec3 horizontal;
    Vec3 vertical;

    // The ray from the eye through the point (u, v) of the screen. u runs
    // from 0 at the left edge to 1 at the right; v from 0 at the bottom to 1
    // at the top.
    Ray rayThrough(double u, double v) const {
        Point onScreen = lowerLeft + horizontal * u + vertical * v;
        return {eye, onScreen - eye};
    }
};

// A camera at `eye` looking toward `target`. The screen sits one unit in
// front of the eye, square to the view direction. Its height is set by the
// vertical field of view (an angle in degrees), and its width by the image's
// shape (`aspect` is width / height) so that circles stay round.
Camera makeCamera(Point eye, Point target, double fovDegrees, double aspect) {
    // Three perpendicular unit vectors: where the camera looks, its right
    // and its up. "Up" starts as the world's +y and is then squared off.
    Vec3 forward = normalize(target - eye);
    Vec3 right = normalize(cross(forward, Vec3{0, 1, 0}));
    Vec3 up = cross(right, forward);

    const double pi = 3.14159265358979323846;
    double height = 2 * std::tan(fovDegrees * pi / 360);  // tan of half the angle, doubled
    Vec3 horizontal = right * (height * aspect);
    Vec3 vertical = up * height;
    Point center = eye + forward;
    return {eye, center - horizontal / 2 - vertical / 2, horizontal, vertical};
}

// ---------------------------------------------------------------- materials

// How a surface responds to light.
struct Material {
    Color color;
    double ambient;    // how much color shows with no direct light at all
    double diffuse;    // strength of the matte, Lambert term
    double specular;   // strength of the shiny highlight
    double shininess;  // larger means a smaller, sharper highlight
    double reflectivity;  // 0 = no mirror, 1 = perfect mirror
};

// ------------------------------------------------------------------- shapes

// Everything the renderer needs to know about where a ray hit a shape.
struct Hit {
    double t;                  // how far along the ray
    Point point;               // the point that was hit
    Vec3 normal;               // unit length, pointing out of the surface
    const Material* material;  // what the surface there is made of
};

// The interface every kind of shape provides.
class Shape {
public:
    virtual ~Shape() = default;

    // The nearest place where `ray` meets this shape with 0 < t < tMax, or
    // nothing. Passing the nearest hit found so far as tMax lets a shape
    // skip work for hits that would be hidden anyway.
    virtual std::optional<Hit> intersect(const Ray& ray, double tMax) const = 0;
};

class Sphere : public Shape {
public:
    Sphere(Point c, double r, Material m) : center(c), radius(r), material(m) {}

    // Solves the quadratic |origin + t direction - center|² = radius².
    std::optional<Hit> intersect(const Ray& ray, double tMax) const override {
        Vec3 oc = ray.origin - center;
        double a = dot(ray.direction, ray.direction);
        double halfB = dot(oc, ray.direction);
        double c = dot(oc, oc) - radius * radius;
        double discriminant = halfB * halfB - a * c;
        if (discriminant < 0) return std::nullopt;

        double root = std::sqrt(discriminant);
        double t = (-halfB - root) / a;  // try the nearer root first
        if (t <= 0 || t >= tMax) {
            t = (-halfB + root) / a;
            if (t <= 0 || t >= tMax) return std::nullopt;
        }
        Point point = ray.at(t);
        return Hit{t, point, (point - center) / radius, &material};
    }

private:
    Point center;
    double radius;
    Material material;
};

// A flat surface that goes on forever: every point p with (p - point)·normal = 0.
class Plane : public Shape {
public:
    Plane(Point p, Vec3 n, Material m) : point(p), normal(normalize(n)), material(m) {}

    std::optional<Hit> intersect(const Ray& ray, double tMax) const override {
        double approach = dot(ray.direction, normal);
        if (std::abs(approach) < 1e-12) return std::nullopt;  // the ray runs parallel to the plane
        double t = dot(point - ray.origin, normal) / approach;
        if (t <= 0 || t >= tMax) return std::nullopt;
        return Hit{t, ray.at(t), normal, &material};
    }

private:
    Point point;
    Vec3 normal;
    Material material;
};

// Three corners. The normal follows the right-hand rule: seen from the side
// it points toward, the corners a, b, c run counterclockwise.
class Triangle : public Shape {
public:
    Triangle(Point p0, Point p1, Point p2, Material m)
        : a(p0), edge1(p1 - p0), edge2(p2 - p0), normal(normalize(cross(p1 - p0, p2 - p0))), material(m) {}

    // Möller–Trumbore: solve origin + t direction = a + u edge1 + v edge2
    // for t, u and v. (u, v) says where in the triangle the point is; it is
    // inside when u ≥ 0, v ≥ 0 and u + v ≤ 1.
    std::optional<Hit> intersect(const Ray& ray, double tMax) const override {
        Vec3 p = cross(ray.direction, edge2);
        double determinant = dot(edge1, p);
        if (std::abs(determinant) < 1e-12) return std::nullopt;  // the ray runs parallel
        double inverse = 1 / determinant;

        Vec3 s = ray.origin - a;
        double u = dot(s, p) * inverse;
        if (u < 0 || u > 1) return std::nullopt;
        Vec3 q = cross(s, edge1);
        double v = dot(ray.direction, q) * inverse;
        if (v < 0 || u + v > 1) return std::nullopt;

        double t = dot(edge2, q) * inverse;
        if (t <= 0 || t >= tMax) return std::nullopt;
        return Hit{t, ray.at(t), normal, &material};
    }

private:
    Point a;
    Vec3 edge1, edge2;  // from corner a to the other two corners
    Vec3 normal;
    Material material;
};

// -------------------------------------------------------------------- scene

// A point light: it shines equally in all directions from `position`.
struct Light {
    Point position;
    double intensity;  // 1 is full strength
};

struct Scene {
    std::vector<std::unique_ptr<Shape>> shapes;
    std::vector<Light> lights;
};

// The nearest hit along `ray` among all the shapes. Each hit becomes the new
// limit, so a farther shape can never replace a nearer one.
std::optional<Hit> closestHit(const Scene& scene, const Ray& ray) {
    std::optional<Hit> closest;
    double tMax = kInfinity;
    for (const auto& shape : scene.shapes) {
        if (std::optional<Hit> hit = shape->intersect(ray, tMax)) {
            closest = hit;
            tMax = hit->t;
        }
    }
    return closest;
}

// Whether anything lies between `point` and `light`. The shadow ray's
// direction is the whole way to the light, so the light sits at t = 1 and
// only hits with t < 1 can block it. Any hit will do; we don't need the
// nearest one.
bool inShadow(const Scene& scene, Point point, const Light& light) {
    Ray toLight{point, light.position - point};
    for (const auto& shape : scene.shapes)
        if (shape->intersect(toLight, 1)) return true;
    return false;
}

// ----------------------------------------------------------------- lighting

// The mirror image of direction `d` about a surface with unit normal `n`.
Vec3 reflect(Vec3 d, Vec3 n) { return d - n * (2 * dot(d, n)); }

// The Phong model, summed over every light that reaches the point:
// ambient + diffuse + specular.
// `toEye` is a unit vector from the surface back toward the viewer.
Color shade(const Scene& scene, const Hit& hit, Vec3 toEye) {
    const Material& material = *hit.material;
    Color color = material.color * material.ambient;
    Point lifted = hit.point + hit.normal * kEpsilon;  // see kEpsilon
    for (const Light& light : scene.lights) {
        Vec3 toLight = normalize(light.position - hit.point);
        double diffuse = dot(hit.normal, toLight);
        if (diffuse <= 0) continue;                    // the light is behind the surface
        if (inShadow(scene, lifted, light)) continue;  // something blocks the light
        Vec3 mirror = reflect(-toLight, hit.normal);
        double specular = std::pow(std::max(0.0, dot(mirror, toEye)), material.shininess);
        Color white{1, 1, 1};
        color = color + (material.color * (material.diffuse * diffuse) +
                         white * (material.specular * specular)) * light.intensity;
    }
    return color;
}

// ------------------------------------------------------------------ tracing

// What a ray sees when it hits nothing: a sky that deepens from pale at the
// horizon to blue overhead, and painted ground below the horizon.
Color background(const Ray& ray) {
    double up = normalize(ray.direction).y;  // -1 straight down, 1 straight up
    if (up < 0) return Color{0.5, 0.45, 0.4} * (1 + up);  // darker as the ray points more steeply down
    Color horizon{0.9, 0.95, 1.0}, zenith{0.35, 0.55, 0.9};
    double blend = std::sqrt(up);  // 0 at the horizon, 1 overhead; the root deepens the blue sooner
    return horizon * (1 - blend) + zenith * blend;
}

// The color seen along `ray`. `depth` counts the bounces that led here.
Color trace(const Scene& scene, const Ray& ray, int depth) {
    std::optional<Hit> hit = closestHit(scene, ray);
    if (!hit) return background(ray);
    // Light the side of the surface the ray arrived on. That matters for
    // flat shapes, which can be seen from either side.
    if (dot(hit->normal, ray.direction) > 0) hit->normal = -hit->normal;
    Color color = shade(scene, *hit, -normalize(ray.direction));

    // A mirror mixes in what the bounced ray sees.
    double reflectivity = hit->material->reflectivity;
    if (reflectivity > 0 && depth < kMaxDepth) {
        Ray bounce{hit->point + hit->normal * kEpsilon, reflect(ray.direction, hit->normal)};
        color = color * (1 - reflectivity) + trace(scene, bounce, depth + 1) * reflectivity;
    }
    return color;
}

// -------------------------------------------------------------------- setup

Scene makeScene() {
    // color, ambient, diffuse, specular, shininess, reflectivity
    const Material floor{{0.75, 0.75, 0.72}, 0.15, 0.8, 0.0, 1, 0.25};
    const Material red{{0.9, 0.15, 0.1}, 0.1, 0.8, 0.5, 60, 0};
    const Material blue{{0.15, 0.3, 0.9}, 0.1, 0.8, 0.5, 60, 0};
    const Material green{{0.2, 0.75, 0.25}, 0.1, 0.8, 0.3, 20, 0};
    const Material mirror{{0.9, 0.9, 0.9}, 0.05, 0.1, 0.9, 200, 0.9};
    const Material gold{{0.9, 0.7, 0.25}, 0.1, 0.8, 0.4, 40, 0};

    Scene scene;
    scene.shapes.push_back(std::make_unique<Plane>(Point{0, 0, 0}, Vec3{0, 1, 0}, floor));
    scene.shapes.push_back(std::make_unique<Sphere>(Point{0, 0.8, -0.5}, 0.8, red));
    scene.shapes.push_back(std::make_unique<Sphere>(Point{-1.9, 0.5, 0.3}, 0.5, blue));
    scene.shapes.push_back(std::make_unique<Sphere>(Point{1.7, 0.4, 0.6}, 0.4, green));
    scene.shapes.push_back(std::make_unique<Sphere>(Point{1.6, 0.9, -2.2}, 0.9, mirror));

    // A pyramid: four triangles from the corners of a square base up to a
    // point. The floor closes the bottom.
    const Point apex{-1.6, 1.9, -4.2};
    const Point base[4] = {{-2.5, 0, -3.3}, {-0.7, 0, -3.3}, {-0.7, 0, -5.1}, {-2.5, 0, -5.1}};
    for (int i = 0; i < 4; ++i)
        scene.shapes.push_back(std::make_unique<Triangle>(base[i], base[(i + 1) % 4], apex, gold));
    scene.lights.push_back({{-20, 40, 30}, 0.9});  // the main light: high, left, behind the camera
    scene.lights.push_back({{30, 20, 40}, 0.3});   // a dim fill light on the right
    return scene;
}

// ------------------------------------------------------------------- output

unsigned char toByte(double value) {
    return static_cast<unsigned char>(255.99 * std::clamp(value, 0.0, 1.0));
}

void addPixel(std::vector<unsigned char>& pixels, Color color) {
    pixels.push_back(toByte(color.x));
    pixels.push_back(toByte(color.y));
    pixels.push_back(toByte(color.z));
}

int main(int argc, char** argv) {
    const std::string path = argc > 1 ? argv[1] : "step10.png";
    const int width = 640, height = 360;
    const Camera camera = makeCamera({0, 1.8, 7.5}, {0, 0.8, -0.5}, 30, double(width) / height);
    const Scene scene = makeScene();

    std::vector<unsigned char> pixels;
    pixels.reserve(static_cast<std::size_t>(width) * height * 3);
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            // Aim at the center of each cell of the grid and average. Rows
            // count down from the top of the image, but v counts up from the
            // bottom of the screen.
            Color sum;
            for (int i = 0; i < kSamples; ++i) {
                for (int j = 0; j < kSamples; ++j) {
                    double u = (col + (j + 0.5) / kSamples) / width;
                    double v = 1 - (row + (i + 0.5) / kSamples) / height;
                    sum = sum + trace(scene, camera.rayThrough(u, v), 0);
                }
            }
            addPixel(pixels, sum / (kSamples * kSamples));
        }
    }

    if (!png::write(path, width, height, pixels)) {
        std::fprintf(stderr, "could not write %s\n", path.c_str());
        return 1;
    }
    std::printf("wrote %s\n", path.c_str());
    return 0;
}
