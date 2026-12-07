#pragma once
// A ray is a half-line: every point P(t) = origin + t * direction, t >= 0.
//
// Ray tracing boils down to asking "for which t does this ray touch that
// surface?" and keeping the smallest positive answer.

#include "math/Vec3.h"

namespace rt {

struct Ray {
    Point3 origin;
    Vec3 direction;  // the renderer keeps this unit length, so t is a distance

    constexpr Point3 at(double t) const { return origin + t * direction; }
};

/// Rays never start exactly on a surface without trouble: rounding error puts
/// the origin a hair inside or outside it, and the ray immediately "hits" the
/// surface it is leaving. That shows up as speckled black dots called
/// "shadow acne". Nudging secondary-ray origins off the surface by this much
/// (in scene units) avoids it.
constexpr double kSurfaceEpsilon = 1e-6;

}  // namespace rt
