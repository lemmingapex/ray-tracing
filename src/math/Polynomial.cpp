#include "math/Polynomial.h"

#include <algorithm>
#include <cmath>

namespace rt::poly {

namespace {

constexpr double kPi = 3.14159265358979323846;

// Closed-form solutions subtract nearly equal numbers, so "zero" has to
// mean "zero give or take rounding".
constexpr double kNearZero = 1e-12;
bool nearZero(double x) { return std::fabs(x) < kNearZero; }

int sortRoots(double roots[], int n) {
    std::sort(roots, roots + n);
    return n;
}

}  // namespace

int solveQuadratic(double a, double b, double c, double roots[2]) {
    if (a == 0.0) {  // linear: b x + c = 0
        if (b == 0.0) return 0;
        roots[0] = -c / b;
        return 1;
    }
    const double discriminant = b * b - 4.0 * a * c;
    if (discriminant < 0.0) return 0;
    // The textbook (-b +/- sqrt(D)) / 2a loses precision when b*b >> 4ac:
    // one of the two roots subtracts nearly equal numbers. Computing q
    // first, with the sign that adds magnitudes, and using roots q/a and
    // c/q (their product is c/a) avoids that.
    const double q = -0.5 * (b + std::copysign(std::sqrt(discriminant), b));
    roots[0] = q / a;
    roots[1] = q != 0.0 ? c / q : roots[0];
    return sortRoots(roots, 2);
}

int solveCubic(double a, double b, double c, double d, double roots[3]) {
    if (a == 0.0) return solveQuadratic(b, c, d, roots);
    // Normalize to x^3 + A x^2 + B x + C, then substitute x = y - A/3 to get
    // the "depressed" cubic y^3 + 3p y + 2q = 0, which has no y^2 term.
    const double A = b / a, B = c / a, C = d / a;
    const double sqA = A * A;
    const double p = (-sqA / 3.0 + B) / 3.0;
    const double q = (2.0 / 27.0 * A * sqA - A * B / 3.0 + C) / 2.0;
    const double cubeP = p * p * p;
    const double D = q * q + cubeP;  // sign tells how many real roots

    int n;
    if (nearZero(D)) {
        if (nearZero(q)) {  // one triple root
            roots[0] = 0.0;
            n = 1;
        } else {  // one single and one double root
            const double u = std::cbrt(-q);
            roots[0] = 2.0 * u;
            roots[1] = -u;
            n = 2;
        }
    } else if (D < 0.0) {  // three distinct real roots: use the trigonometric form
        const double phi = std::acos(std::clamp(-q / std::sqrt(-cubeP), -1.0, 1.0)) / 3.0;
        const double t = 2.0 * std::sqrt(-p);
        roots[0] = t * std::cos(phi);
        roots[1] = -t * std::cos(phi + kPi / 3.0);
        roots[2] = -t * std::cos(phi - kPi / 3.0);
        n = 3;
    } else {  // one real root (Cardano)
        const double sqrtD = std::sqrt(D);
        roots[0] = std::cbrt(sqrtD - q) - std::cbrt(sqrtD + q);
        n = 1;
    }
    for (int i = 0; i < n; ++i) roots[i] -= A / 3.0;  // undo the substitution
    return sortRoots(roots, n);
}

int solveQuartic(double a, double b, double c, double d, double e, double roots[4]) {
    if (a == 0.0) return solveCubic(b, c, d, e, roots);
    // Normalize to x^4 + A x^3 + B x^2 + C x + D, then substitute x = y - A/4
    // to get the depressed quartic y^4 + p y^2 + q y + r = 0.
    const double A = b / a, B = c / a, C = d / a, D = e / a;
    const double sqA = A * A;
    const double p = -3.0 / 8.0 * sqA + B;
    const double q = sqA * A / 8.0 - A * B / 2.0 + C;
    const double r = -3.0 / 256.0 * sqA * sqA + sqA * B / 16.0 - A * C / 4.0 + D;

    int n = 0;
    if (nearZero(r)) {
        // y (y^3 + p y + q) = 0: zero is a root, the rest come from a cubic.
        roots[0] = 0.0;
        n = 1 + solveCubic(1.0, 0.0, p, q, roots + 1);
    } else {
        // Ferrari: find z with  y^4 + p y^2 + q y + r = (y^2 + z)^2 - (u y - v')^2,
        // i.e. a root of the "resolvent cubic". The quartic then splits into
        // two quadratics.
        // Any real root works in exact arithmetic; the largest is the most
        // robust, because it keeps 2z - p from dipping below zero by rounding.
        double cubicRoots[3];
        const int cubicCount = solveCubic(1.0, -p / 2.0, -r, r * p / 2.0 - q * q / 8.0, cubicRoots);
        const double z = cubicRoots[cubicCount - 1];

        double u = z * z - r;
        double v = 2.0 * z - p;
        if (nearZero(u)) u = 0.0;
        else if (u > 0.0) u = std::sqrt(u);
        else return 0;
        if (nearZero(v)) v = 0.0;
        else if (v > 0.0) v = std::sqrt(v);
        else return 0;

        n = solveQuadratic(1.0, q < 0.0 ? -v : v, z - u, roots);
        n += solveQuadratic(1.0, q < 0.0 ? v : -v, z + u, roots + n);
    }

    for (int i = 0; i < n; ++i) {
        double x = roots[i] - A / 4.0;  // undo the substitution
        // Polish with Newton's method on the original polynomial: the closed
        // form above can be off in the last several digits, and ray tracing
        // needs hit points that sit on the surface.
        for (int step = 0; step < 3; ++step) {
            const double f = (((a * x + b) * x + c) * x + d) * x + e;
            const double df = ((4.0 * a * x + 3.0 * b) * x + 2.0 * c) * x + d;
            if (df == 0.0) break;
            x -= f / df;
        }
        roots[i] = x;
    }
    return sortRoots(roots, n);
}

}  // namespace rt::poly
