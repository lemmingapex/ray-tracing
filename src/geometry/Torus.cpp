#include "geometry/Torus.h"

#include <algorithm>
#include <cmath>

#include "math/Polynomial.h"

namespace rt {

Torus::Torus(const Point3& center, const Vec3& axis, double majorRadius, double minorRadius, const Material& material)
    : Torus(LocalFrame::alongZ(center, axis), majorRadius, minorRadius, material) {}

Torus::Torus(const LocalFrame& frame, double majorRadius, double minorRadius, const Material& material)
    : Primitive(material), frame_(frame), major_(majorRadius), minor_(minorRadius) {}

std::optional<double> Torus::intersect(const Ray& worldRay, double tMin, double tMax) const {
    const Ray local = frame_.toLocal(worldRay);

    // Work in units of the major radius R: then the ring has radius 1 and
    // the tube radius is r/R, whatever the size of the scene. The quartic
    // below involves fourth powers of lengths, so without this a torus 10
    // times larger would have coefficients 10^4 times larger, and the
    // solver's "is this nearly zero?" tests would mean something different
    // at every size. Distances along the ray are measured with a unit
    // direction, so in these units t = s * R / |D|.
    const double toUnits = 1.0 / major_;
    const double speed = length(local.direction);
    const double sPerT = speed * toUnits;
    const Vec3 d = local.direction / speed;
    const Point3 start = local.origin * toUnits;
    const double tube = minor_ * toUnits;
    const double sMin = tMin * sPerT;
    const double sMax = tMax * sPerT;

    // Step 1: a cheap early-out, and better precision. The torus fits inside
    // a sphere of radius 1 + tube. Skip rays that miss that sphere, and
    // start the quartic from where the ray enters it: coefficients computed
    // from a nearby origin are much smaller, so rounding error is too.
    const double bound = 1.0 + tube;
    const double halfB = dot(start, d);
    const double c = dot(start, start) - bound * bound;
    const double disc = halfB * halfB - c;  // |d| = 1, so a = 1
    if (disc < 0.0) return std::nullopt;
    const double exitS = -halfB + std::sqrt(disc);
    if (exitS <= sMin) return std::nullopt;
    const double entryS = std::max(0.0, -halfB - std::sqrt(disc));
    const Point3 o = start + entryS * d;

    // Step 2: the torus equation. With ring radius 1 and tube radius r, a
    // point (x, y, z) is on the torus when
    //     (x^2 + y^2 + z^2 + 1 - r^2)^2 = 4 (x^2 + y^2)
    // (the point's distance from the z axis, minus 1, and its height z must
    // form a right triangle with hypotenuse r). Substituting the ray
    // P = o + s*d and expanding gives a quartic in s. With |d| = 1, and
    // G = |o|^2 + 1 - r^2 and H = o.d:
    const double G = dot(o, o) + 1.0 - tube * tube;
    const double H = dot(o, d);
    const double dxy = d.x * d.x + d.y * d.y;
    const double odxy = o.x * d.x + o.y * d.y;
    const double oxy = o.x * o.x + o.y * o.y;
    double roots[4];
    const int n = poly::solveQuartic(1.0,                           // s^4
                                     4.0 * H,                       // s^3
                                     4.0 * H * H + 2.0 * G - 4.0 * dxy,  // s^2
                                     4.0 * G * H - 8.0 * odxy,      // s^1
                                     G * G - 4.0 * oxy,             // s^0
                                     roots);

    // A line can cross a torus up to four times; we want the nearest in range.
    for (int i = 0; i < n; ++i) {  // roots are sorted ascending
        const double s = entryS + roots[i];
        if (s > sMin && s < sMax) return s / sPerT;
    }
    return std::nullopt;
}

Vec3 Torus::normalAt(const Point3& worldPoint) const {
    // The nearest point on the center circle is straight out from the axis
    // at distance R. The normal points from there to the surface point.
    const Point3 p = frame_.pointToLocal(worldPoint);
    const double rho = std::sqrt(p.x * p.x + p.y * p.y);  // > 0 because r < R
    const Point3 onCircle(major_ * p.x / rho, major_ * p.y / rho, 0.0);
    return frame_.directionToWorld(normalize(p - onCircle));
}

std::unique_ptr<Primitive> Torus::transformed(const Similarity& t) const {
    return std::unique_ptr<Primitive>(
        new Torus(frame_.transformed(t), t.scale * major_, t.scale * minor_, material()));
}

AABB Torus::bounds() const {
    const double reach = major_ + minor_;
    return frame_.boundsOf(Point3(-reach, -reach, -minor_), Point3(reach, reach, minor_));
}

}  // namespace rt
