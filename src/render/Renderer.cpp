#include "render/Renderer.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <thread>
#include <vector>

namespace rt {

namespace {

constexpr double kInfinity = std::numeric_limits<double>::infinity();

/// Moves a point a tiny step off a surface along its normal, so a ray
/// leaving the surface does not immediately re-hit it (see kSurfaceEpsilon).
Point3 offsetFromSurface(const Point3& p, const Vec3& normal) { return p + kSurfaceEpsilon * normal; }

/// The fraction of light that a smooth surface reflects, where a ray going
/// from a material with refractive index n1 into one with index n2 meets it
/// at angle i (cosI = cos i). The rest goes through. These are Fresnel's
/// equations, averaged over the two polarizations of light. Glass reflects
/// about 4% of light that hits it head on, and nearly all of it at a
/// grazing angle. Going from glass into air at a steep enough angle, no
/// light gets out at all: "total internal reflection".
double fresnel(double cosI, double n1, double n2) {
    const double eta = n1 / n2;
    const double sin2T = eta * eta * (1.0 - cosI * cosI);  // Snell's law, squared
    if (sin2T >= 1.0) return 1.0;                          // total internal reflection
    const double cosT = std::sqrt(1.0 - sin2T);
    const double rs = (n1 * cosI - n2 * cosT) / (n1 * cosI + n2 * cosT);
    const double rp = (n1 * cosT - n2 * cosI) / (n1 * cosT + n2 * cosI);
    return 0.5 * (rs * rs + rp * rp);
}

/// The direction of a ray bent by Snell's law, n1 sin(i) = n2 sin(t), as
/// it passes from index n1 into index n2. `d` is the unit direction and `n`
/// the unit normal on the side the ray comes from. Callers check fresnel()
/// first, so total internal reflection never reaches here.
Vec3 refract(const Vec3& d, const Vec3& n, double n1, double n2) {
    const double eta = n1 / n2;
    const double cosI = -dot(d, n);
    const double cosT = std::sqrt(std::max(0.0, 1.0 - eta * eta * (1.0 - cosI * cosI)));
    // The part of d along the surface shrinks by eta; the part along the
    // normal is whatever makes the result unit length.
    return eta * d + (eta * cosI - cosT) * n;
}

/// How much light gets along a shadow ray to a point `distance` away, per
/// color channel: 1 if nothing is in the way and 0 if something opaque is.
/// Glass lets some through, tinted by its diffuse color, and less at
/// grazing angles, where it reflects more (fresnel). The light doesn't bend
/// on the way, so glass casts a lighter shadow but no bright focused spot.
Color transmittance(const Scene& scene, const Ray& ray, double distance, RenderStats* counters) {
    if (counters) ++counters->shadowRays;
    if (!scene.hasTransparency()) {
        // The common case: any hit at all means shadow, and the BVH can stop
        // at the first one it finds.
        return scene.anyHit(ray, kSurfaceEpsilon, distance) ? Color(0.0) : Color(1.0);
    }
    Color through(1.0);
    double tMin = kSurfaceEpsilon;
    for (int crossing = 0; crossing < 32; ++crossing) {
        const auto hit = scene.closestHit(ray, tMin, distance);
        if (!hit) return through;
        const Primitive& shape = *hit->primitive;
        const Material& m = shape.material();
        if (m.transparency <= 0.0) return Color(0.0);
        const double cosine = dot(shape.normalAt(ray.at(hit->t)), ray.direction);
        const bool entering = !shape.isSolid() || cosine < 0.0;
        const double n1 = entering ? 1.0 : m.refractiveIndex, n2 = entering ? m.refractiveIndex : 1.0;
        through = through * (m.transparency * (1.0 - fresnel(std::fabs(cosine), n1, n2)));
        if (entering) through = through * m.diffuse;
        tMin = hit->t;  // look for the next surface beyond this one
    }
    return Color(0.0);
}

/// How much of a light reaches point p, with normal N, per color channel.
///
/// A point light is one shadow ray. A light with a radius is a ball, and
/// from p it looks like a disk: shoot `samples` shadow rays at points spread
/// over that disk and average them. Where some get through and others
/// don't, p is in the penumbra, the soft edge of the shadow.
///
/// The points form a sunflower spiral (each one turned the "golden angle"
/// from the last, at a radius that grows with the square root of its
/// number), which covers the disk evenly. The whole spiral is turned by a
/// random angle for each pixel sample. With the same spiral everywhere,
/// the penumbra would show as a few sharp copies of the shadow; with a
/// different turn for every sample they blur into fine noise, which
/// anti-aliasing then averages away.
Color lightReaching(const Scene& scene, const Point3& p, const Vec3& N, const Light& light, int samples,
                    Random* random, RenderStats* counters) {
    const Point3 from = offsetFromSurface(p, N);
    if (light.radius <= 0.0 || samples <= 1) {
        const Vec3 toLight = light.position - p;
        const double distance = length(toLight);
        return transmittance(scene, Ray{from, toLight / distance}, distance - kSurfaceEpsilon, counters);
    }

    // Two directions across the disk, both at right angles to the direction
    // of the light. Building them from the normal, rather than from fixed
    // world axes, keeps the pattern the same if the whole scene is turned.
    const Vec3 w = normalize(light.position - p);
    Vec3 u = cross(w, N);
    if (lengthSquared(u) < 1e-12) u = cross(w, std::fabs(w.x) < 0.9 ? Vec3(1, 0, 0) : Vec3(0, 1, 0));
    u = normalize(u);
    const Vec3 v = cross(w, u);

    constexpr double kGoldenAngle = 2.39996322972865332;  // pi * (3 - sqrt 5) radians
    const double turn = random ? 2.0 * kPi * random->uniform() : 0.0;
    Color sum(0.0);
    for (int k = 0; k < samples; ++k) {
        const double r = light.radius * std::sqrt((k + 0.5) / samples);
        const double angle = k * kGoldenAngle + turn;
        const Point3 target = light.position + r * (std::cos(angle) * u + std::sin(angle) * v);
        const Vec3 toTarget = target - p;
        const double distance = length(toTarget);
        const Vec3 direction = toTarget / distance;
        if (dot(direction, N) <= 0.0) continue;  // this part of the light is below the surface's horizon
        sum += transmittance(scene, Ray{from, direction}, distance - kSurfaceEpsilon, counters);
    }
    return sum / samples;
}

/// Light arriving at a point, split into the diffuse part (matte color,
/// including ambient) and the specular part (the white highlight). They are
/// kept apart because glass hides its diffuse color but keeps its highlight.
struct Lighting {
    Color diffuse;
    Color specular;
};

/// The Phong reflection model (Blinn's variant, using the half-vector).
///
///   color = ka * Ia                                    ambient
///         + sum over lights of:
///             kd * I * (N . L)                         diffuse
///           + ks * I * (N . H)^n                       specular
///
///   N = surface normal         L = direction to the light
///   V = direction to the eye   H = normalize(L + V), halfway between L and V
///
/// Diffuse light depends only on how squarely the light hits the surface
/// (Lambert's cosine law). The specular highlight is brightest when N lines
/// up with H, i.e. when the surface would mirror the light into the eye.
/// With shadows on, each light's share is scaled by how much of it reaches
/// the point (lightReaching).
Lighting localIllumination(const Scene& scene, const Point3& p, const Vec3& N, const Vec3& V,
                           const Material& m, const RenderOptions& options, Random* random,
                           RenderStats* counters) {
    Lighting lit{m.ambient * scene.ambientIntensity, Color(0.0)};
    const bool withShadows = options.mode == RenderMode::Full;

    for (const Light& light : scene.lights) {
        const Vec3 L = normalize(light.position - p);

        // The light is behind the surface: the object shadows itself.
        const double NdotL = dot(N, L);
        if (NdotL <= 0.0) continue;

        // Shadow rays: is anything between this point and the light? Only
        // hits closer than the light count -- an object *behind* the light
        // cannot block it.
        Color reaching(1.0);
        if (withShadows) {
            reaching = lightReaching(scene, p, N, light, options.shadowSamples, random, counters);
            if (reaching.x <= 0.0 && reaching.y <= 0.0 && reaching.z <= 0.0) continue;
        }

        const Vec3 H = normalize(L + V);
        const double NdotH = std::max(0.0, dot(N, H));
        lit.diffuse += reaching * m.diffuse * (light.intensity * NdotL);
        lit.specular += reaching * (m.specular * light.intensity * std::pow(NdotH, m.shininess));
    }
    return lit;
}

}  // namespace

bool parseRenderMode(const std::string& name, RenderMode& mode) {
    if (name == "flat") mode = RenderMode::Flat;
    else if (name == "local") mode = RenderMode::Local;
    else if (name == "full") mode = RenderMode::Full;
    else if (name == "normals") mode = RenderMode::Normals;
    else if (name == "depth") mode = RenderMode::Depth;
    else return false;
    return true;
}

Color traceRay(const Scene& scene, const Ray& ray, const RenderOptions& options, int depth,
               RenderStats* counters, Random* random) {
    // 1. Visibility: what is the nearest thing along this ray?
    const auto hit = scene.closestHit(ray, kSurfaceEpsilon, kInfinity);
    if (!hit) return options.mode == RenderMode::Depth ? Color(0.0) : scene.background;

    const Point3 p = ray.at(hit->t);
    const Primitive& shape = *hit->primitive;
    const Material& m = shape.material();

    // 2. Orientation: make the normal face the side the ray came from, so a
    //    triangle looks the same from both sides and the inside of a sphere
    //    can be lit if the eye is inside it. Whether it had to be flipped
    //    tells glass whether the ray is going in or coming out.
    Vec3 N = shape.normalAt(p);
    const bool fromInside = dot(N, ray.direction) > 0.0;
    if (fromInside) N = -N;

    switch (options.mode) {
        case RenderMode::Flat:
            return m.diffuse;
        case RenderMode::Normals:
            return 0.5 * (N + Vec3(1.0));
        case RenderMode::Depth:
            // Packed as (distance, coverage) so anti-aliasing can average
            // it; render() turns it into a grey level afterwards.
            return {hit->t, 1.0, 0.0};
        case RenderMode::Local:
        case RenderMode::Full:
            break;
    }

    // 3. Lighting (with shadow rays in Full mode).
    const bool full = options.mode == RenderMode::Full;
    const Vec3 V = -ray.direction;
    const Lighting lit = localIllumination(scene, p, N, V, m, options, random, counters);
    Color color = lit.diffuse + lit.specular;
    if (!full || depth >= options.maxDepth) return color;

    // 4. Reflection: a mirror shows whatever a ray bounced off it sees.
    //    Recursion is what makes this a *ray tracer* (Whitted, 1980); the
    //    depth limit stops two facing mirrors from recursing forever.
    if (m.reflectivity > 0.0) {
        if (counters) ++counters->reflectionRays;
        const Ray bounced{offsetFromSurface(p, N), reflect(ray.direction, N)};
        const Color reflected = traceRay(scene, bounced, options, depth + 1, counters, random);
        color = (1.0 - m.reflectivity) * color + m.reflectivity * reflected;
    }

    // 5. Refraction: glass both reflects and lets light through, in a ratio
    //    set by the angle (fresnel). The ray that goes through bends by
    //    Snell's law, which is what makes a glass ball show the world upside
    //    down. Flat shapes are thin sheets: the ray goes straight on.
    if (m.transparency > 0.0) {
        const bool solid = shape.isSolid();
        const bool entering = !solid || !fromInside;
        const double n1 = entering ? 1.0 : m.refractiveIndex;  // the outside is air
        const double n2 = entering ? m.refractiveIndex : 1.0;
        const double cosI = -dot(ray.direction, N);
        const double reflectance = fresnel(cosI, n1, n2);

        Color glass = lit.specular;
        if (reflectance > 0.0) {
            if (counters) ++counters->reflectionRays;
            const Ray bounced{offsetFromSurface(p, N), reflect(ray.direction, N)};
            glass += reflectance * traceRay(scene, bounced, options, depth + 1, counters, random);
        }
        if (reflectance < 1.0) {
            if (counters) ++counters->refractionRays;
            const Vec3 direction = solid ? refract(ray.direction, N, n1, n2) : ray.direction;
            const Ray through{offsetFromSurface(p, -N), direction};
            Color seen = traceRay(scene, through, options, depth + 1, counters, random);
            if (entering) seen = seen * m.diffuse;  // light inside colored glass takes on its color
            glass += (1.0 - reflectance) * seen;
        }
        color = (1.0 - m.transparency) * color + m.transparency * glass;
    }
    return color;
}

namespace {

/// Converts the (distance, coverage) pairs produced in Depth mode into grey
/// levels: nearest surface = white, farthest = dark grey, nothing = black.
void normalizeDepthImage(Image& image) {
    double nearest = kInfinity, farthest = 0.0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const Color& c = image.at(x, y);
            if (c.y <= 0.0) continue;
            const double t = c.x / c.y;  // average distance over the samples that hit
            nearest = std::min(nearest, t);
            farthest = std::max(farthest, t);
        }
    }
    const double range = farthest > nearest ? farthest - nearest : 1.0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            Color& c = image.at(x, y);
            const double coverage = c.y;
            const double t = coverage > 0.0 ? c.x / coverage : 0.0;
            c = Color(coverage * (1.0 - 0.8 * (t - nearest) / range));
        }
    }
}

}  // namespace

Image render(const Scene& scene, const RenderOptions& options, RenderStats* stats) {
    if (!scene.isPrepared()) throw std::logic_error("render(): call Scene::prepare() first");
    if (options.samplesPerAxis < 1) throw std::invalid_argument("render(): samplesPerAxis must be >= 1");

    const auto start = std::chrono::steady_clock::now();
    const int width = scene.width, height = scene.height;
    Image image(width, height);

    const int n = options.samplesPerAxis;
    const double sampleWeight = 1.0 / (n * n);

    // Each pixel is independent of every other -- ray tracing is
    // "embarrassingly parallel". Threads repeatedly grab the next unrendered
    // row until none are left, which balances the load automatically (some
    // rows are much more expensive than others).
    int threadCount = options.threads > 0 ? options.threads
                                          : static_cast<int>(std::thread::hardware_concurrency());
    threadCount = std::clamp(threadCount, 1, height);

    std::atomic<int> nextRow{0};
    // One set of ray counters per thread, each on its own cache line: if
    // threads incremented counters sharing a line, the CPU cores would keep
    // stealing that line from each other ("false sharing").
    struct alignas(64) ThreadCounters {
        RenderStats stats;
    };
    std::vector<ThreadCounters> counters(static_cast<std::size_t>(threadCount));

    auto worker = [&](int id) {
        RenderStats& c = counters[static_cast<std::size_t>(id)].stats;
        for (int row = nextRow++; row < height; row = nextRow++) {
            // Image rows count down from the top; the camera's v counts up
            // from the bottom of the screen.
            const int yFromBottom = height - 1 - row;
            for (int x = 0; x < width; ++x) {
                // Anti-aliasing: average an n x n grid of rays spread evenly
                // across the pixel instead of one ray through its center.
                Color sum(0.0);
                for (int sy = 0; sy < n; ++sy) {
                    for (int sx = 0; sx < n; ++sx) {
                        const double u = (x + (sx + 0.5) / n) / width;
                        const double v = (yFromBottom + (sy + 0.5) / n) / height;
                        ++c.primaryRays;
                        Random random = Random::forPixel(x, row, sy * n + sx);
                        sum += traceRay(scene, scene.camera.rayThrough(u, v), options, 0, &c, &random);
                    }
                }
                image.at(x, row) = sum * sampleWeight;
            }
        }
    };

    if (threadCount == 1) {
        worker(0);
    } else {
        std::vector<std::thread> pool;
        pool.reserve(static_cast<std::size_t>(threadCount));
        for (int i = 0; i < threadCount; ++i) pool.emplace_back(worker, i);
        for (auto& t : pool) t.join();
    }

    if (options.mode == RenderMode::Depth) normalizeDepthImage(image);

    // The last step: gamma-encode the colors for the screen. The debugging
    // views (normals and depth) are not colors, so they are left as they are.
    const bool showsColors = options.mode == RenderMode::Flat || options.mode == RenderMode::Local ||
                             options.mode == RenderMode::Full;
    if (showsColors && scene.gamma != 1.0) image.encodeGamma(scene.gamma);

    if (stats) {
        *stats = RenderStats{};
        for (const auto& c : counters) {
            stats->primaryRays += c.stats.primaryRays;
            stats->shadowRays += c.stats.shadowRays;
            stats->reflectionRays += c.stats.reflectionRays;
            stats->refractionRays += c.stats.refractionRays;
        }
        stats->threadsUsed = threadCount;
        stats->seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    }
    return image;
}

}  // namespace rt
