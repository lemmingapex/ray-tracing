#include "geometry/Triangle.h"

#include <cmath>

namespace rt {

Triangle::Triangle(const Point3& v0, const Point3& v1, const Point3& v2, const Material& material)
    : Primitive(material), v0_(v0), edge1_(v1 - v0), edge2_(v2 - v0) {
    const Vec3 n = cross(edge1_, edge2_);
    const double len = length(n);
    // A degenerate (zero-area) triangle has no normal; it can never be hit
    // either (see the det == 0 case below), so any value will do.
    normal_ = len > 0.0 ? n / len : Vec3(0, 0, 1);
}

std::optional<double> Triangle::intersect(const Ray& ray, double tMin, double tMax) const {
    // Moller-Trumbore algorithm.
    //
    // Any point in the triangle's plane can be written with barycentric
    // coordinates (u, v):   P = v0 + u*edge1 + v*edge2
    // and the point is inside the triangle exactly when
    //     u >= 0,  v >= 0,  u + v <= 1.
    // Setting that equal to the ray  O + tD  gives three linear equations in
    // three unknowns (t, u, v), which Cramer's rule solves with a few cross
    // and dot products. We bail out as soon as u or v shows we have missed.
    const Vec3 p = cross(ray.direction, edge2_);
    const double det = dot(edge1_, p);
    // det == 0 means the ray runs parallel to the triangle's plane.
    if (det == 0.0) return std::nullopt;
    const double invDet = 1.0 / det;

    const Vec3 s = ray.origin - v0_;
    const double u = dot(s, p) * invDet;
    // Written as !(inside) rather than (outside) so that NaN also counts as a miss.
    if (!(u >= 0.0 && u <= 1.0)) return std::nullopt;

    const Vec3 q = cross(s, edge1_);
    const double v = dot(ray.direction, q) * invDet;
    if (!(v >= 0.0 && u + v <= 1.0)) return std::nullopt;

    const double t = dot(edge2_, q) * invDet;
    if (t <= tMin || t >= tMax) return std::nullopt;
    return t;
}

Vec3 Triangle::normalAt(const Point3& /*p*/) const {
    // Flat: the same normal everywhere on the triangle.
    return normal_;
}

std::unique_ptr<Primitive> Triangle::transformed(const Similarity& t) const {
    return std::make_unique<Triangle>(t.point(v0_), t.point(v0_ + edge1_), t.point(v0_ + edge2_), material());
}

AABB Triangle::bounds() const {
    AABB box(v0_, v0_ + edge1_);
    box.expand(v0_ + edge2_);
    return box;
}

}  // namespace rt
