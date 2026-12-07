// Step 14: glass.
//
// Glass both reflects and lets light through. The light that goes through
// bends as it crosses the surface (refraction, by Snell's law), and how much
// is reflected instead depends on the angle (Fresnel's equations, here in
// Schlick's approximation). This step adds transparent materials and puts a
// glass ball in the scene.
//
// Chapter: docs/build-your-own/14-glass.md
// Build:   c++ -std=c++17 -O2 -o step14 14_glass.cpp
// Run:     ./step14 [output.png]

#include "png.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <optional>
#include <random>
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
Vec3 divide(Vec3 a, Vec3 b) { return {a.x / b.x, a.y / b.y, a.z / b.z}; }  // each part separately

using Point = Vec3;
using Color = Vec3;

const double kInfinity = std::numeric_limits<double>::infinity();

// How far to lift a new ray off the surface it starts on. Rounding errors
// put a computed hit point a hair above or below the true surface; a ray
// starting below it would hit the surface it is leaving.
const double kEpsilon = 1e-6;

// The most times a ray may bounce off mirrors or pass through glass.
const int kMaxDepth = 5;

// Each pixel is split into a kSamples × kSamples grid, one ray per cell.
const int kSamples = 3;

// Shadow rays per light with a radius. More rays make smoother soft shadows
// and take longer.
const int kShadowRays = 16;

// A screen showing the value v (from 0 to 1) gives out about v^2.2 of its
// full light. That exponent is called gamma.
const double kGamma = 2.2;

// Colors are easiest to choose by how they look on screen, but the renderer
// needs the amount of light each one stands for: undo the screen's curve.
Color fromScreen(Color c) { return {std::pow(c.x, kGamma), std::pow(c.y, kGamma), std::pow(c.z, kGamma)}; }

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
    double transparency = 0;     // 0 = opaque, 1 = clear glass
    double refractiveIndex = 1;  // how much it bends light: 1.33 water, 1.5 glass
};

// ------------------------------------------------------------------- frames

// Turns `v` by degrees.x about the x axis, then by degrees.y about the y
// axis, then by degrees.z about the z axis. Each turn moves two of the three
// coordinates and leaves the third alone. A positive angle turns the way
// the fingers of your right hand curl when the thumb points along the axis.
Vec3 turn(Vec3 v, Vec3 degrees) {
    const double radians = 3.14159265358979323846 / 180;
    double c = std::cos(degrees.x * radians), s = std::sin(degrees.x * radians);
    v = {v.x, c * v.y - s * v.z, s * v.y + c * v.z};
    c = std::cos(degrees.y * radians), s = std::sin(degrees.y * radians);
    v = {c * v.x + s * v.z, v.y, -s * v.x + c * v.z};
    c = std::cos(degrees.z * radians), s = std::sin(degrees.z * radians);
    v = {c * v.x - s * v.y, s * v.x + c * v.y, v.z};
    return v;
}

// A shape's own coordinate system: an origin, and three axes that are unit
// vectors at right angles to each other. In its own frame a box or an
// ellipsoid sits on the origin with its edges or axes along x, y and z.
// Turning and moving don't stretch anything, so a ray's t is the same in
// the frame as in the world.
struct Frame {
    Point origin;
    Vec3 x, y, z;  // the frame's axes, in world coordinates

    Frame(Point o, Vec3 degrees)
        : origin(o), x(turn({1, 0, 0}, degrees)), y(turn({0, 1, 0}, degrees)), z(turn({0, 0, 1}, degrees)) {}

    // World to frame: how far the vector goes along each of the frame's axes.
    Vec3 toLocal(Vec3 v) const { return {dot(v, x), dot(v, y), dot(v, z)}; }
    Ray toLocal(const Ray& ray) const { return {toLocal(ray.origin - origin), toLocal(ray.direction)}; }
    // Frame to world: so far along x, so far along y, so far along z.
    Vec3 toWorld(Vec3 v) const { return x * v.x + y * v.y + z * v.z; }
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

// A box `size` wide (x), tall (y) and deep (z), centered on `center` and
// turned by `degrees` (see turn).
class Box : public Shape {
public:
    Box(Point center, Vec3 size, Vec3 degrees, Material m) : frame(center, degrees), half(size / 2), material(m) {}

    // In its own frame the box is the space between -half and +half on each
    // axis: three "slabs". Along the ray, each slab is one stretch of t, and
    // the ray is inside the box where all three stretches overlap.
    std::optional<Hit> intersect(const Ray& worldRay, double tMax) const override {
        Ray ray = frame.toLocal(worldRay);
        const double origin[3] = {ray.origin.x, ray.origin.y, ray.origin.z};
        const double direction[3] = {ray.direction.x, ray.direction.y, ray.direction.z};
        const double extent[3] = {half.x, half.y, half.z};
        const Vec3 axes[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

        double tNear = -kInfinity, tFar = kInfinity;  // where the ray enters and leaves the box
        Vec3 nearNormal, farNormal;                   // and the faces it does that through
        for (int i = 0; i < 3; ++i) {
            if (direction[i] == 0) {  // parallel to this slab: always inside it, or never
                if (std::abs(origin[i]) > extent[i]) return std::nullopt;
                continue;
            }
            double tLow = (-extent[i] - origin[i]) / direction[i];  // the -extent face
            double tHigh = (extent[i] - origin[i]) / direction[i];  // the +extent face
            Vec3 lowNormal = -axes[i], highNormal = axes[i];
            if (tLow > tHigh) {  // the ray runs toward -extent: it meets +extent first
                std::swap(tLow, tHigh);
                std::swap(lowNormal, highNormal);
            }
            if (tLow > tNear) tNear = tLow, nearNormal = lowNormal;
            if (tHigh < tFar) tFar = tHigh, farNormal = highNormal;
            if (tNear > tFar) return std::nullopt;  // the stretches don't overlap: a miss
        }
        // From inside the box (as inside glass), the ray only meets the far side.
        if (tNear > 0 && tNear < tMax) return Hit{tNear, worldRay.at(tNear), frame.toWorld(nearNormal), &material};
        if (tFar > 0 && tFar < tMax) return Hit{tFar, worldRay.at(tFar), frame.toWorld(farNormal), &material};
        return std::nullopt;
    }

private:
    Frame frame;  // origin at the center
    Vec3 half;    // half the size
    Material material;
};

// A sphere stretched by a different amount along each axis: `radii.x` along
// its own x axis, and so on. Then it is turned by `degrees` (see turn).
class Ellipsoid : public Shape {
public:
    Ellipsoid(Point center, Vec3 r, Vec3 degrees, Material m) : frame(center, degrees), radii(r), material(m) {}

    // In its own frame the ellipsoid is x²/a² + y²/b² + z²/c² = 1. Dividing
    // every x by a, every y by b and every z by c squashes it into a sphere
    // of radius 1. Squash the ray's origin and direction the same way, and
    // the point at t on the squashed ray is the squashed point at t on the
    // real one: solve for the sphere, and t is the answer.
    std::optional<Hit> intersect(const Ray& worldRay, double tMax) const override {
        Ray local = frame.toLocal(worldRay);
        Vec3 o = divide(local.origin, radii), d = divide(local.direction, radii);
        double a = dot(d, d);
        double halfB = dot(o, d);
        double c = dot(o, o) - 1;
        double discriminant = halfB * halfB - a * c;
        if (discriminant < 0) return std::nullopt;

        double root = std::sqrt(discriminant);
        double t = (-halfB - root) / a;
        if (t <= 0 || t >= tMax) {
            t = (-halfB + root) / a;
            if (t <= 0 || t >= tMax) return std::nullopt;
        }
        // The normal is not "out from the center", as on a sphere. It is the
        // gradient of the equation: (x/a², y/b², z/c²), in the frame.
        Point p = local.at(t);
        Vec3 normal = normalize(divide(divide(p, radii), radii));
        return Hit{t, worldRay.at(t), frame.toWorld(normal), &material};
    }

private:
    Frame frame;  // origin at the center
    Vec3 radii;
    Material material;
};

// -------------------------------------------------------------------- scene

// A light: a ball of light that shines equally in all directions. With a
// radius of 0 it is a single point.
struct Light {
    Point position;    // the center
    double intensity;  // 1 is full strength
    double radius;     // larger lights make softer shadows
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

// How much light gets from `target`, a point on a light, to `point`: 1 if
// nothing is in the way, 0 if something opaque is. The shadow ray's
// direction is the whole way to the target, so the target sits at t = 1 and
// only hits with t < 1 can block it. A transparent shape lets through its
// share of the light. (Real glass also bends that light and focuses it into
// bright spots; following that is beyond a ray tracer like this one.)
double lightThrough(const Scene& scene, Point point, Point target) {
    Ray toTarget{point, target - point};
    double through = 1;
    for (const auto& shape : scene.shapes) {
        if (std::optional<Hit> hit = shape->intersect(toTarget, 1)) {
            through *= hit->material->transparency;
            if (through == 0) return 0;  // opaque: no need to look further
        }
    }
    return through;
}

// Random numbers, for picking points on lights. A fixed seed makes every
// run produce the same picture.
std::mt19937 randomEngine(1);

double randomBetween(double low, double high) {
    return std::uniform_real_distribution<double>(low, high)(randomEngine);
}

// A random point inside a ball: pick random points in the cube around the
// ball until one lands inside it. About half do.
Point randomPointInBall(Point center, double radius) {
    while (true) {
        Vec3 p{randomBetween(-1, 1), randomBetween(-1, 1), randomBetween(-1, 1)};
        if (dot(p, p) <= 1) return center + p * radius;
    }
}

// How much of `light` reaches `point`: 1 in full light, 0 in full shadow,
// and in between in the penumbra. A point light needs one shadow ray. For a
// ball of light, send kShadowRays rays to random points of it and average
// what gets through.
double lightReaching(const Scene& scene, Point point, const Light& light) {
    if (light.radius == 0) return lightThrough(scene, point, light.position);
    double total = 0;
    for (int i = 0; i < kShadowRays; ++i)
        total += lightThrough(scene, point, randomPointInBall(light.position, light.radius));
    return total / kShadowRays;
}

// ----------------------------------------------------------------- lighting

// The mirror image of direction `d` about a surface with unit normal `n`.
Vec3 reflect(Vec3 d, Vec3 n) { return d - n * (2 * dot(d, n)); }

// The fraction of light that a surface between two materials reflects; the
// rest goes through. n1 and n2 are the refractive indices of the side the
// light comes from and the side it goes to, and `cosine` is the cosine of
// the larger of the two angles the light makes with the normal. Head on,
// glass reflects about 4%; at a grazing angle, nearly everything. This is
// Christophe Schlick's approximation of Fresnel's equations.
double schlick(double cosine, double n1, double n2) {
    double r0 = (n1 - n2) / (n1 + n2);
    r0 = r0 * r0;  // the reflectance head on
    return r0 + (1 - r0) * std::pow(1 - cosine, 5);
}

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
        if (diffuse <= 0) continue;  // the light is behind the surface
        double reaching = lightReaching(scene, lifted, light);
        if (reaching == 0) continue;  // something blocks all of the light
        Vec3 mirror = reflect(-toLight, hit.normal);
        double specular = std::pow(std::max(0.0, dot(mirror, toEye)), material.shininess);
        Color white{1, 1, 1};
        color = color + (material.color * (material.diffuse * diffuse) +
                         white * (material.specular * specular)) * (light.intensity * reaching);
    }
    return color;
}

// ------------------------------------------------------------------ tracing

// What a ray sees when it hits nothing: a sky that deepens from pale at the
// horizon to blue overhead, and painted ground below the horizon. These are
// screen colors, so they are converted like the materials' colors.
Color background(const Ray& ray) {
    double up = normalize(ray.direction).y;  // -1 straight down, 1 straight up
    if (up < 0) return fromScreen(Color{0.5, 0.45, 0.4} * (1 + up));  // darker as the ray points more steeply down
    Color horizon{0.9, 0.95, 1.0}, zenith{0.35, 0.55, 0.9};
    double blend = std::sqrt(up);  // 0 at the horizon, 1 overhead; the root deepens the blue sooner
    return fromScreen(horizon * (1 - blend) + zenith * blend);
}

// The color seen along `ray`. `depth` counts the bounces that led here.
Color trace(const Scene& scene, const Ray& ray, int depth) {
    std::optional<Hit> hit = closestHit(scene, ray);
    if (!hit) return background(ray);
    // Light the side of the surface the ray arrived on. That matters for
    // flat shapes, which can be seen from either side. A ray arriving on the
    // inside of a ball of glass is on its way out.
    bool inside = dot(hit->normal, ray.direction) > 0;
    if (inside) hit->normal = -hit->normal;
    Color color = shade(scene, *hit, -normalize(ray.direction));

    // A mirror mixes in what the bounced ray sees.
    double reflectivity = hit->material->reflectivity;
    if (reflectivity > 0 && depth < kMaxDepth) {
        Ray bounce{hit->point + hit->normal * kEpsilon, reflect(ray.direction, hit->normal)};
        color = color * (1 - reflectivity) + trace(scene, bounce, depth + 1) * reflectivity;
    }

    // Glass mixes what a reflected ray sees with what a ray that goes
    // through, bent, sees.
    double transparency = hit->material->transparency;
    if (transparency > 0 && depth < kMaxDepth) {
        Vec3 d = normalize(ray.direction);
        Vec3 n = hit->normal;
        double n1 = 1, n2 = hit->material->refractiveIndex;  // from air into glass...
        if (inside) std::swap(n1, n2);                       // ...or from glass out into air
        double ratio = n1 / n2;
        double cosI = -dot(d, n);
        double sin2T = ratio * ratio * (1 - cosI * cosI);  // Snell's law, squared

        // If sin2T > 1 there is no angle for the light to leave at: it all
        // reflects back inside ("total internal reflection").
        double reflected = 1;
        Color through;
        if (sin2T <= 1) {
            double cosT = std::sqrt(1 - sin2T);
            reflected = schlick(std::min(cosI, cosT), n1, n2);
            Vec3 bent = d * ratio + n * (ratio * cosI - cosT);
            through = trace(scene, Ray{hit->point - n * kEpsilon, bent}, depth + 1);  // start just past the surface
        }
        Ray bounce{hit->point + n * kEpsilon, reflect(d, n)};
        Color glass = trace(scene, bounce, depth + 1) * reflected + through * (1 - reflected);
        color = color * (1 - transparency) + glass * transparency;
    }
    return color;
}

// -------------------------------------------------------------------- setup

Scene makeScene() {
    // color, ambient, diffuse, specular, shininess, reflectivity. The colors
    // are the same as before, but now they are converted to amounts of
    // light. Ambient light is weaker: gamma encoding brightens dim values
    // the most, so the old amount would wash out the shadows.
    const Material floor{fromScreen({0.75, 0.75, 0.72}), 0.03, 0.8, 0.0, 1, 0.25};
    const Material red{fromScreen({0.9, 0.15, 0.1}), 0.02, 0.8, 0.5, 60, 0};
    const Material blue{fromScreen({0.15, 0.3, 0.9}), 0.02, 0.8, 0.5, 60, 0};
    const Material green{fromScreen({0.2, 0.75, 0.25}), 0.02, 0.8, 0.3, 20, 0};
    const Material mirror{fromScreen({0.9, 0.9, 0.9}), 0.01, 0.1, 0.9, 200, 0.9};
    const Material gold{fromScreen({0.9, 0.7, 0.25}), 0.02, 0.8, 0.4, 40, 0};
    // color, ambient, diffuse, specular, shininess, reflectivity,
    // transparency, refractive index. Only the 10% that isn't transparent
    // shows the color and the highlight, so the highlight is strong.
    const Material glass{fromScreen({1, 1, 1}), 0, 0, 1, 300, 0, 0.9, 1.5};
    const Material wood{fromScreen({0.7, 0.45, 0.25}), 0.02, 0.8, 0.2, 20, 0};
    const Material shell{fromScreen({0.95, 0.9, 0.8}), 0.02, 0.8, 0.3, 30, 0};

    Scene scene;
    scene.shapes.push_back(std::make_unique<Plane>(Point{0, 0, 0}, Vec3{0, 1, 0}, floor));
    scene.shapes.push_back(std::make_unique<Sphere>(Point{0, 0.8, -0.5}, 0.8, red));
    scene.shapes.push_back(std::make_unique<Sphere>(Point{-1.9, 0.5, 0.3}, 0.5, blue));
    scene.shapes.push_back(std::make_unique<Sphere>(Point{1.7, 0.4, 0.6}, 0.4, green));
    scene.shapes.push_back(std::make_unique<Sphere>(Point{1.6, 0.9, -2.2}, 0.9, mirror));
    scene.shapes.push_back(std::make_unique<Sphere>(Point{-0.8, 0.55, 1.6}, 0.55, glass));

    // A crate turned 40 degrees about the vertical, and an egg lying on its
    // side, turned 40 degrees. Each rests on the floor: its center is as
    // high as it reaches down.
    scene.shapes.push_back(std::make_unique<Box>(Point{2.9, 0.4, -0.6}, Vec3{0.8, 0.8, 0.8}, Vec3{0, 40, 0}, wood));
    scene.shapes.push_back(
        std::make_unique<Ellipsoid>(Point{0.6, 0.28, 2.3}, Vec3{0.4, 0.28, 0.28}, Vec3{0, 40, 0}, shell));

    // A pyramid: four triangles from the corners of a square base up to a
    // point. The floor closes the bottom.
    const Point apex{-1.6, 1.9, -4.2};
    const Point base[4] = {{-2.5, 0, -3.3}, {-0.7, 0, -3.3}, {-0.7, 0, -5.1}, {-2.5, 0, -5.1}};
    for (int i = 0; i < 4; ++i)
        scene.shapes.push_back(std::make_unique<Triangle>(base[i], base[(i + 1) % 4], apex, gold));
    scene.lights.push_back({{-20, 40, 30}, 0.9, 8});  // the main light: high, left, behind the camera
    scene.lights.push_back({{30, 20, 40}, 0.3, 0});   // a dim fill light on the right, still a point
    return scene;
}

// ------------------------------------------------------------------- output

// Gamma encoding: the screen will raise the value to the power 2.2, so
// raise it to 1/2.2 first, and the screen gives out the light we computed.
unsigned char toByte(double value) {
    double encoded = std::pow(std::clamp(value, 0.0, 1.0), 1 / kGamma);
    return static_cast<unsigned char>(255.99 * encoded);
}

void addPixel(std::vector<unsigned char>& pixels, Color color) {
    pixels.push_back(toByte(color.x));
    pixels.push_back(toByte(color.y));
    pixels.push_back(toByte(color.z));
}

int main(int argc, char** argv) {
    const std::string path = argc > 1 ? argv[1] : "step14.png";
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
