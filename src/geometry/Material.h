#pragma once
// Material: how a surface responds to light, in the Phong reflection model.

#include "math/Vec3.h"

namespace rt {

struct Material {
    Color diffuse;              // kd: matte color, scaled by how directly light hits
    Color ambient;              // ka: color under the constant "ambient" fill light
    double specular = 0.0;      // ks: strength of the shiny highlight (white)
    double shininess = 1.0;     // n:  highlight tightness; large = small, sharp highlight
    double reflectivity = 0.0;  // 0 = no mirror, 1 = perfect mirror
};

}  // namespace rt
