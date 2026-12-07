#pragma once
// Material: how a surface responds to light: the Phong reflection model,
// plus how much of it is a mirror and how much is clear like glass.

#include "math/Vec3.h"

namespace rt {

struct Material {
    Color diffuse;              // kd: matte color, scaled by how directly light hits
    Color ambient;              // ka: color under the constant "ambient" fill light
    double specular = 0.0;      // ks: strength of the shiny highlight (white)
    double shininess = 1.0;     // n:  highlight tightness; large = small, sharp highlight
    double reflectivity = 0.0;  // 0 = no mirror, 1 = perfect mirror
    double transparency = 0.0;  // 0 = opaque, 1 = completely clear (glass, water)
    double refractiveIndex = 1.0;  // how strongly it bends light: 1 air, 1.33 water, 1.5 glass
};

}  // namespace rt
