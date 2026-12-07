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
Color localIllumination(const Scene& scene, const Point3& p, const Vec3& N, const Vec3& V,
                        const Material& m, bool withShadows, RenderStats* counters) {
    Color color = m.ambient * scene.ambientIntensity;

    for (const PointLight& light : scene.lights) {
        Vec3 L = light.position - p;
        const double distanceToLight = length(L);
        L /= distanceToLight;

        // The light is behind the surface: the object shadows itself.
        const double NdotL = dot(N, L);
        if (NdotL <= 0.0) continue;

        // Shadow ray: is anything between this point and the light? Only
        // hits closer than the light count -- an object *behind* the light
        // cannot block it.
        if (withShadows) {
            if (counters) ++counters->shadowRays;
            const Ray shadowRay{offsetFromSurface(p, N), L};
            if (scene.anyHit(shadowRay, kSurfaceEpsilon, distanceToLight - kSurfaceEpsilon)) continue;
        }

        const Vec3 H = normalize(L + V);
        const double NdotH = std::max(0.0, dot(N, H));
        color += m.diffuse * (light.intensity * NdotL);
        color += Color(m.specular * light.intensity * std::pow(NdotH, m.shininess));
    }
    return color;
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
               RenderStats* counters) {
    // 1. Visibility: what is the nearest thing along this ray?
    const auto hit = scene.closestHit(ray, kSurfaceEpsilon, kInfinity);
    if (!hit) return options.mode == RenderMode::Depth ? Color(0.0) : scene.background;

    const Point3 p = ray.at(hit->t);
    const Material& m = hit->primitive->material();

    // 2. Orientation: make the normal face the side the ray came from, so a
    //    triangle looks the same from both sides and the inside of a sphere
    //    can be lit if the eye is inside it.
    Vec3 N = hit->primitive->normalAt(p);
    if (dot(N, ray.direction) > 0.0) N = -N;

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
    Color color = localIllumination(scene, p, N, V, m, full, counters);

    // 4. Reflection: a mirror shows whatever a ray bounced off it sees.
    //    Recursion is what makes this a *ray tracer* (Whitted, 1980); the
    //    depth limit stops two facing mirrors from recursing forever.
    if (full && m.reflectivity > 0.0 && depth < options.maxDepth) {
        if (counters) ++counters->reflectionRays;
        const Ray bounced{offsetFromSurface(p, N), reflect(ray.direction, N)};
        const Color reflected = traceRay(scene, bounced, options, depth + 1, counters);
        color = (1.0 - m.reflectivity) * color + m.reflectivity * reflected;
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
                        sum += traceRay(scene, scene.camera.rayThrough(u, v), options, 0, &c);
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

    if (stats) {
        *stats = RenderStats{};
        for (const auto& c : counters) {
            stats->primaryRays += c.stats.primaryRays;
            stats->shadowRays += c.stats.shadowRays;
            stats->reflectionRays += c.stats.reflectionRays;
        }
        stats->threadsUsed = threadCount;
        stats->seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    }
    return image;
}

}  // namespace rt
