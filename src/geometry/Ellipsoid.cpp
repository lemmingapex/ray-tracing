#include "geometry/Ellipsoid.h"

#include <cmath>

namespace rt {

Ellipsoid::Ellipsoid(const Point3& center, const Vec3& radii, const Vec3& rotationDegrees,
                     const Material& material)
    : Ellipsoid(LocalFrame::rotated(center, rotationDegrees), radii, material) {}

Ellipsoid::Ellipsoid(const LocalFrame& frame, const Vec3& radii, const Material& material)
    : Primitive(material), frame_(frame), radii_(radii),
      inverseRadii_(1.0 / radii.x, 1.0 / radii.y, 1.0 / radii.z) {}

std::optional<double> Ellipsoid::intersect(const Ray& worldRay, double tMin, double tMax) const {
    // Two changes of coordinates turn the ellipsoid into the unit sphere:
    //   1. Move the ray into the ellipsoid's frame. Now the ellipsoid is
    //      x^2/a^2 + y^2/b^2 + z^2/c^2 = 1, centered on the origin.
    //   2. Divide every x by a, y by b and z by c. Now it is x^2 + y^2 + z^2 = 1.
    // Step 2 squashes the origin and the direction alike, so the point at
    // parameter t on the squashed ray is the squashed point at t on the
    // original ray: t means the same in every space, and the sphere's t is
    // the answer. (The squashed direction is not unit length, which is why
    // the quadratic keeps its `a` term.)
    const Ray local = frame_.toLocal(worldRay);
    const Vec3 o = local.origin * inverseRadii_;
    const Vec3 d = local.direction * inverseRadii_;

    // The unit sphere's quadratic, as in Sphere::intersect.
    const double a = dot(d, d);
    const double halfB = dot(o, d);
    const double c = dot(o, o) - 1.0;
    const double discriminant = halfB * halfB - a * c;
    if (discriminant < 0.0) return std::nullopt;

    const double sqrtD = std::sqrt(discriminant);
    double t = (-halfB - sqrtD) / a;
    if (t <= tMin || t >= tMax) {
        t = (-halfB + sqrtD) / a;
        if (t <= tMin || t >= tMax) return std::nullopt;
    }
    return t;
}

Vec3 Ellipsoid::normalAt(const Point3& worldPoint) const {
    // For a surface f(x, y, z) = 0 the normal is the gradient of f. Here
    // f = x^2/a^2 + y^2/b^2 + z^2/c^2 - 1, so the normal is proportional to
    // (x/a^2, y/b^2, z/c^2). It is NOT simply the direction from the
    // center, which only works for spheres.
    const Point3 p = frame_.pointToLocal(worldPoint);
    const Vec3 gradient = p * inverseRadii_ * inverseRadii_;
    return frame_.directionToWorld(normalize(gradient));
}

std::unique_ptr<Primitive> Ellipsoid::transformed(const Similarity& t) const {
    return std::unique_ptr<Primitive>(new Ellipsoid(frame_.transformed(t), t.scale * radii_, material()));
}

AABB Ellipsoid::bounds() const {
    // The surface is every point  center + a*u*X + b*v*Y + c*w*Z  with
    // u^2 + v^2 + w^2 = 1, where X, Y, Z are the ellipsoid's axes in world
    // space. Along world axis i that reaches at most the length of the
    // vector (a*X[i], b*Y[i], c*Z[i]): a box that touches the surface.
    const Vec3 X = frame_.axis(0) * radii_.x, Y = frame_.axis(1) * radii_.y, Z = frame_.axis(2) * radii_.z;
    Vec3 halfExtent;
    for (int i = 0; i < 3; ++i) halfExtent[i] = std::sqrt(X[i] * X[i] + Y[i] * Y[i] + Z[i] * Z[i]);
    return {frame_.origin() - halfExtent, frame_.origin() + halfExtent};
}

}  // namespace rt
