// Step 5: the Phong lighting model.
//
// Lambert's law alone leaves the shadowed side pitch black and the ball looks
// chalky. The Phong model adds two more terms: a little ambient light
// everywhere, so nothing is completely black, and a specular highlight, the
// bright spot where the light reflects toward the eye. A Material says how
// much of each term a surface has.
//
// Chapter: docs/build-your-own/05-phong.md
// Build:   c++ -std=c++17 -O2 -o step05 05_phong.cpp
// Run:     ./step05 [output.png]

#include "png.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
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

// ------------------------------------------------------------------ spheres

// Where `ray` first meets the sphere, as the ray's t, or nothing if it misses.
//
// A point p is on the sphere when |p - center|² = radius². Putting the ray's
// point, origin + t * direction, in place of p gives a quadratic in t:
//     a t² + 2 halfB t + c = 0
// with a = d·d, halfB = oc·d, c = oc·oc - radius², where d is the direction
// and oc runs from the center to the ray's origin.
std::optional<double> hitSphere(Point center, double radius, const Ray& ray) {
    Vec3 oc = ray.origin - center;
    double a = dot(ray.direction, ray.direction);
    double halfB = dot(oc, ray.direction);
    double c = dot(oc, oc) - radius * radius;
    double discriminant = halfB * halfB - a * c;
    if (discriminant < 0) return std::nullopt;  // no real roots: the ray misses

    double root = std::sqrt(discriminant);
    double t = (-halfB - root) / a;           // the nearer of the two roots
    if (t <= 0) t = (-halfB + root) / a;      // behind us; we may be inside the sphere
    if (t <= 0) return std::nullopt;          // the whole sphere is behind us
    return t;
}

// ----------------------------------------------------------------- lighting

// How a surface responds to light.
struct Material {
    Color color;
    double ambient;    // how much color shows with no direct light at all
    double diffuse;    // strength of the matte, Lambert term
    double specular;   // strength of the shiny highlight
    double shininess;  // larger means a smaller, sharper highlight
};

// A point light: it shines equally in all directions from `position`.
struct Light {
    Point position;
    double intensity;  // 1 is full strength
};

// The mirror image of direction `d` about a surface with unit normal `n`.
Vec3 reflect(Vec3 d, Vec3 n) { return d - n * (2 * dot(d, n)); }

// The Phong model: ambient + diffuse + specular. `normal` and `toEye` are
// unit vectors; `toEye` points from the surface back toward the viewer.
Color phong(const Material& material, Point point, Vec3 normal, Vec3 toEye, const Light& light) {
    Color color = material.color * material.ambient;
    Vec3 toLight = normalize(light.position - point);
    double diffuse = dot(normal, toLight);
    if (diffuse > 0) {  // otherwise the light is behind the surface
        // The highlight is brightest where the light's mirror direction
        // points straight at the eye.
        Vec3 mirror = reflect(-toLight, normal);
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

// The color seen along `ray`.
Color trace(const Ray& ray) {
    const Point center{0, 0.8, -0.5};
    const double radius = 0.8;
    // color, ambient, diffuse, specular, shininess
    const Material red{{0.9, 0.15, 0.1}, 0.1, 0.8, 0.5, 60};
    const Light light{{-20, 40, 30}, 0.9};  // high up, to the left and behind the camera

    if (std::optional<double> t = hitSphere(center, radius, ray)) {
        Point point = ray.at(*t);
        Vec3 normal = (point - center) / radius;  // unit length, pointing out
        Vec3 toEye = -normalize(ray.direction);
        return phong(red, point, normal, toEye, light);
    }
    return background(ray);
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
    const std::string path = argc > 1 ? argv[1] : "step05.png";
    const int width = 640, height = 360;
    const Camera camera = makeCamera({0, 1.8, 7.5}, {0, 0.8, -0.5}, 30, double(width) / height);

    std::vector<unsigned char> pixels;
    pixels.reserve(static_cast<std::size_t>(width) * height * 3);
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            // Aim at the center of the pixel. Rows count down from the top of
            // the image, but v counts up from the bottom of the screen.
            double u = (col + 0.5) / width;
            double v = 1 - (row + 0.5) / height;
            addPixel(pixels, trace(camera.rayThrough(u, v)));
        }
    }

    if (!png::write(path, width, height, pixels)) {
        std::fprintf(stderr, "could not write %s\n", path.c_str());
        return 1;
    }
    std::printf("wrote %s\n", path.c_str());
    return 0;
}
