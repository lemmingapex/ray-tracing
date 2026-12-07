#include "geometry/Ellipsoid.h"

#include <cmath>

namespace rt {

Ellipsoid::Ellipsoid(const Point3& center, const Vec3& semiAxes, double thetaDegrees,
                     double phiDegrees, const Material& material)
    : Ellipsoid(center, semiAxes,
                Mat3::rotationX(degreesToRadians(thetaDegrees)) * Mat3::rotationY(degreesToRadians(phiDegrees)),
                material) {}

Ellipsoid::Ellipsoid(const Point3& center, const Vec3& semiAxes, const Mat3& worldToLocal,
                     const Material& material)
    : Primitive(material), center_(center), semiAxes_(semiAxes), worldToLocal_(worldToLocal) {
    // In the ellipsoid's own (local) frame, with semi-axes a, b, c:
    //     x^2/a^2 + y^2/b^2 + z^2/c^2 = 1   <=>   Y^T A Y = 1,  A = diag(1/a^2, 1/b^2, 1/c^2)
    // A world point X maps into the local frame by Y = R (X - C). Substituting:
    //     (X - C)^T (R^T A R) (X - C) = 1
    // so Q = R^T A R describes the rotated ellipsoid directly in world space.
    // It is computed once here rather than once per ray.
    const Mat3& R = worldToLocal;
    const Mat3 A = Mat3::diagonal(1.0 / (semiAxes.x * semiAxes.x), 1.0 / (semiAxes.y * semiAxes.y),
                                  1.0 / (semiAxes.z * semiAxes.z));
    const Mat3 Rt = R.transposed();
    quadric_ = Rt * A * R;

    // Surface points are X = C + M u for unit vectors u, with M = R^T S and
    // S = diag(a, b, c). The largest reach along world axis i is then the
    // length of row i of M -- which gives a tight bounding box.
    const Mat3 M = Rt * Mat3::diagonal(semiAxes.x, semiAxes.y, semiAxes.z);
    for (int i = 0; i < 3; ++i) {
        halfExtent_[i] = std::sqrt(M.m[i][0] * M.m[i][0] + M.m[i][1] * M.m[i][1] +
                                   M.m[i][2] * M.m[i][2]);
    }
}

std::optional<double> Ellipsoid::intersect(const Ray& ray, double tMin, double tMax) const {
    // Substitute X = O + tD into (X-C)^T Q (X-C) = 1. With oc = O - C:
    //     (D^T Q D) t^2 + 2 (oc^T Q D) t + (oc^T Q oc - 1) = 0
    // -- the same quadratic as the sphere, with Q in the middle of each dot.
    const Vec3 oc = ray.origin - center_;
    const Vec3 qd = quadric_ * ray.direction;
    const double a = dot(ray.direction, qd);
    const double halfB = dot(oc, qd);
    const double c = dot(oc, quadric_ * oc) - 1.0;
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

Vec3 Ellipsoid::normalAt(const Point3& p) const {
    // For an implicit surface f(X) = 0, the normal is the gradient of f.
    // f(X) = (X-C)^T Q (X-C) - 1   =>   grad f = 2 Q (X-C)   (Q is symmetric)
    // Note this is NOT simply X - C, which only works for spheres.
    return normalize(quadric_ * (p - center_));
}

std::unique_ptr<Primitive> Ellipsoid::transformed(const Similarity& t) const {
    // Write the similarity as X' = s*M*X + T (M its rotation). A new point X'
    // came from X = M^T (X' - T) / s, so with the new center C' = s*M*C + T:
    //     R (X - C) = R M^T (X' - C') / s
    // That is on the original ellipsoid (semi-axes a) exactly when
    // R M^T (X' - C') is on one with semi-axes s*a. New orientation: R M^T.
    return std::make_unique<Ellipsoid>(t.point(center_), t.scale * semiAxes_,
                                       worldToLocal_ * t.rotation.transposed(), material());
}

AABB Ellipsoid::bounds() const { return {center_ - halfExtent_, center_ + halfExtent_}; }

}  // namespace rt
