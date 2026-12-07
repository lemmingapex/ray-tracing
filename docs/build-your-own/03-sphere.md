# 3. Hit a sphere

[Tutorial home](README.md) · Previous: [2. A camera that shoots rays](02-camera.md) · Next: [4. Diffuse light](04-diffuse.md)

Time to put something in the world. We test every ray against a sphere, and
color the pixel red if the ray hits it. The sphere is the classic first
shape: its test is a single quadratic equation.

![A flat red disk in front of the sky and ground](images/step03.png)

Program: [steps/03_sphere.cpp](../../steps/03_sphere.cpp) ·
Compare: `diff -u steps/02_camera.cpp steps/03_sphere.cpp`

## The math

A sphere with center `C` and radius `r` is every point `P` at distance `r`
from `C`:

```
|P − C|² = r²
```

(Squaring both sides avoids a square root. `|v|²` is `dot(v, v)`.)

The ray's points are `P(t) = O + t·D`. A point is on both when

```
|O + t·D − C|² = r²
```

Call `oc = O − C`, the vector from the center to the ray's origin. Expanding
the dot product of `(oc + t·D)` with itself:

```
(D·D) t² + 2 (oc·D) t + (oc·oc − r²) = 0
```

That is a quadratic `a t² + b t + c = 0` with

```
a = D·D      b = 2 (oc·D)      c = oc·oc − r²
```

and the quadratic formula gives `t = (−b ± √(b² − 4ac)) / 2a`. The part under
the root, the **discriminant**, tells us how many hits there are:

| Discriminant | Roots | Meaning |
| --- | --- | --- |
| negative | none | the ray misses |
| zero | one | the ray grazes the sphere |
| positive | two | the ray goes in at one `t` and out at the other |

Since `b` has a factor of 2, it is neater to use `halfB = oc·D`. The 2s and
4s cancel and the formula becomes `t = (−halfB ± √(halfB² − a·c)) / a`.

## Which root?

With two roots, the smaller `t` is where the ray enters the sphere and the
larger is where it leaves. We want the nearest one that is *in front of* the
eye, so `t > 0`:

- If the smaller root is positive, that's the visible surface.
- If only the larger root is positive, the ray started inside the sphere.
- If both are negative, the whole sphere is behind us. Without this check, a
  sphere behind the camera would show up in the picture.

```cpp
std::optional<double> hitSphere(Point center, double radius, const Ray& ray) {
    Vec3 oc = ray.origin - center;
    double a = dot(ray.direction, ray.direction);
    double halfB = dot(oc, ray.direction);
    double c = dot(oc, oc) - radius * radius;
    double discriminant = halfB * halfB - a * c;
    if (discriminant < 0) return std::nullopt;  // no real roots: the ray misses

    double root = std::sqrt(discriminant);
    double t = (-halfB - root) / a;           // the nearer of the two roots
    if (t <= 0) t = (-halfB + root) / a;      // behind us; we may be inside the sphere
    if (t <= 0) return std::nullopt;          // the whole sphere is behind us
    return t;
}
```

`std::optional<double>` holds either a `t` or nothing (`std::nullopt`), so the
caller can't forget that a ray might miss. Notice that the ray's direction
doesn't have to be a unit vector: `a = D·D` takes care of its length.

Then `trace` uses it:

```cpp
Color trace(const Ray& ray) {
    if (hitSphere({0, 0.8, -0.5}, 0.8, ray)) return {0.9, 0.15, 0.1};
    return background(ray);
}
```

The sphere's radius is 0.8 and its center is 0.8 above the ground, so it
rests on the ground (which is still only painted on the background).

## Why it looks flat

Every pixel that sees the sphere gets exactly the same red, so we see a disk,
not a ball. Our eyes judge shape from *shading*, the way brightness changes
across a surface as it turns toward or away from the light. That's the next
chapter.

The picture does show something already, though: the disk is round, which
means the camera's aspect ratio is right.

## Exercises

1. Add a second, smaller sphere in a different color, partly in front of the
   first. Make sure the nearer one is drawn in front no matter which you test
   first.
2. Move the sphere to `z = 10`, behind the camera. Check that it disappears.
   Then remove the `if (t <= 0)` checks and look again.
3. Color the sphere by its `t` (distance): near points bright, far points
   dark. This is a **depth image**.
4. Put the eye inside the sphere. What do you see, and which root is used?

<details>
<summary>Hint for 1</summary>

Have `trace` call `hitSphere` for both spheres and compare the two `t`
values. Keep the smaller one. Chapter 6 turns this into a loop over a list of
shapes.
</details>

<details>
<summary>Hint for 3</summary>

The eye is about 8 units from the sphere's center, and the ray directions are
about 1 unit long, so the visible `t` values run from a little over 7 at the
front to about 8 at the edges. Map that range to brightness 1 down to 0, with
something like `1 - (t - 7)`, clamped.
</details>

<details>
<summary>Hint for 4</summary>

Every ray starts inside, so the smaller root is always negative and the larger
one is used: you see the inside of the sphere in every direction, and the
image is all red.
</details>
