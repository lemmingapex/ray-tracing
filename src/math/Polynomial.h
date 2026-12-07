#pragma once
// Real roots of polynomials up to degree 4.
//
// Every ray-shape intersection is "substitute the ray into the shape's
// equation and solve for t". Spheres, cylinders and cones give quadratics;
// a torus gives a quartic (degree 4). These functions return the real roots
// in ascending order and say how many there are.

namespace rt::poly {

/// Roots of a x^2 + b x + c = 0. Falls back to the linear case if a == 0.
int solveQuadratic(double a, double b, double c, double roots[2]);

/// Roots of a x^3 + b x^2 + c x + d = 0 (Cardano's method / trigonometric form).
int solveCubic(double a, double b, double c, double d, double roots[3]);

/// Roots of a x^4 + b x^3 + c x^2 + d x + e = 0 (Ferrari's method), each
/// refined with a few Newton steps for accuracy.
int solveQuartic(double a, double b, double c, double d, double e, double roots[4]);

}  // namespace rt::poly
