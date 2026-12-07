#pragma once
// Camera: turns a position on the image into a ray.
//
// The model here is a pinhole camera looking through a window ("screen")
// floating in the scene:
//
//          lowerLeft + vertical              lowerLeft + horizontal + vertical
//                 +----------------------------------+
//                 |                                  |
//                 |        * <- lowerLeft + u*horizontal + v*vertical
//                 |       /                          |
//                 +------/---------------------------+
//          lowerLeft    /                  lowerLeft + horizontal
//                      /
//                   eye (the viewpoint)
//
// For each pixel we pick (u, v) in [0,1] x [0,1], find that point on the
// screen, and shoot a ray from the eye through it.

#include "geometry/Ray.h"
#include "math/Transform.h"

namespace rt {

struct Camera {
    Point3 eye;
    Point3 lowerLeft;
    Vec3 horizontal;  // vector along the bottom edge of the screen
    Vec3 vertical;    // vector along the left edge of the screen

    /// The ray from the eye through screen position (u, v); (0,0) is the
    /// lower-left corner, (1,1) the upper-right. The direction is unit length.
    Ray rayThrough(double u, double v) const {
        const Point3 onScreen = lowerLeft + u * horizontal + v * vertical;
        return {eye, normalize(onScreen - eye)};
    }

    Camera transformed(const Similarity& t) const {
        return {t.point(eye), t.point(lowerLeft), t.vector(horizontal), t.vector(vertical)};
    }
};

}  // namespace rt
