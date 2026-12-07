#pragma once
// Renderer: for every pixel, shoot rays into the scene and compute a color.

#include <cstdint>
#include <string>

#include "image/Image.h"
#include "math/Random.h"
#include "scene/Scene.h"

namespace rt {

/// What to compute for each pixel. The first three follow the order in
/// which a ray tracer is usually built up; the last two are debugging views.
enum class RenderMode {
    Flat,     // step 1: the visible object's diffuse color, no lighting
    Local,    // step 2: Phong lighting, but no shadows or reflections
    Full,     // step 3: lighting + shadows + reflections (the default)
    Normals,  // surface normal as a color: x,y,z -> r,g,b
    Depth,    // distance to the visible surface: near = bright, far = dark
};

/// Parses "flat", "local", "full", "normals" or "depth". Returns false if unknown.
bool parseRenderMode(const std::string& name, RenderMode& mode);

struct RenderOptions {
    RenderMode mode = RenderMode::Full;
    int samplesPerAxis = 1;   // anti-aliasing: N x N rays per pixel
    int maxDepth = 5;         // how many mirror bounces and glass crossings to follow
    int shadowSamples = 16;   // shadow rays per light with a radius (soft shadows)
    int threads = 0;          // 0 = one per CPU core
};

struct RenderStats {
    double seconds = 0.0;
    std::uint64_t primaryRays = 0;
    std::uint64_t shadowRays = 0;
    std::uint64_t reflectionRays = 0;
    std::uint64_t refractionRays = 0;
    int threadsUsed = 0;

    std::uint64_t totalRays() const { return primaryRays + shadowRays + reflectionRays + refractionRays; }
};

/// Renders a prepared scene (see Scene::prepare) into a new image.
Image render(const Scene& scene, const RenderOptions& options, RenderStats* stats = nullptr);

/// The color seen along a single ray -- the heart of the ray tracer.
/// `depth` counts bounces and glass crossings so far. `random` places the
/// shadow rays of soft shadows; without one they use a fixed pattern.
/// Exposed for tests.
Color traceRay(const Scene& scene, const Ray& ray, const RenderOptions& options, int depth = 0,
               RenderStats* counters = nullptr, Random* random = nullptr);

}  // namespace rt
