# 2. A camera that shoots rays

[Tutorial home](README.md) · Previous: [1. Make a picture](01-image.md) · Next: [3. Hit a sphere](03-sphere.md)

Now each pixel's color comes from a *ray*: a line that starts at the eye and
passes through that pixel. This chapter introduces the vectors we need,
builds a camera that makes one ray per pixel, and colors each pixel by the
direction its ray points: sky above the horizon, ground below.

![A pale sky over brown ground that darkens toward the bottom of the picture](images/step02.png)

Program: [steps/02_camera.cpp](../../steps/02_camera.cpp) ·
Compare: `diff -u steps/01_image.cpp steps/02_camera.cpp`

## The idea: tracing backwards

In the real world, light leaves a lamp, bounces around the room, and a tiny
fraction of it ends up in your eye. Simulating that directly wastes almost
all the work on light that never reaches the eye. A ray tracer runs the
journey backwards: for each pixel it sends a ray *out* of the eye and asks
"what does this ray see?" Whatever it hits decides the pixel's color.

Picture holding a window screen at arm's length. Each little square of the
mesh is a pixel. The color you see through a square is the color of whatever
lies behind it along the line from your eye through that square.

## Vectors

Everything in 3D is described with three numbers, `(x, y, z)`. We use one
type, `Vec3`, for three different things:

- **points**: places, like the eye or the center of a sphere;
- **directions**: which way something goes, like a ray or a surface's facing;
- **colors**: red, green, blue.

```cpp
struct Vec3 {
    double x = 0, y = 0, z = 0;
};
```

In this tutorial `y` is up, `x` is to the right and `z` points toward the
viewer, so the camera looks along −z. (This is a *right-handed* coordinate
system: point your right hand's fingers along x and curl them toward y; your
thumb points along z.)

These are the operations we need, all done one component at a time:

| Operation | Code | Meaning |
| --- | --- | --- |
| Add | `a + b` | Move point `a` by direction `b`; or add two colors |
| Subtract | `b - a` | The direction from point `a` to point `b` |
| Scale | `a * s` | Stretch a direction by `s`; or dim a color |
| Dot product | `dot(a, b)` | `a.x*b.x + a.y*b.y + a.z*b.z` |
| Length | `length(a)` | `sqrt(dot(a, a))`, by Pythagoras |
| Normalize | `normalize(a)` | `a / length(a)`: same direction, length 1 (a *unit vector*) |
| Cross product | `cross(a, b)` | A direction perpendicular to both `a` and `b` |

The dot product is the workhorse of ray tracing. For unit vectors it is the
*cosine* of the angle between them: 1 when they point the same way, 0 when
they are perpendicular and −1 when they are opposite. For any vectors, its
sign says whether they point roughly the same way (positive) or roughly
opposite ways (negative).

The cross product of two directions is perpendicular to both. Its direction
follows the right-hand rule: `cross(x-axis, y-axis)` is the z-axis.

## Rays

A ray has a starting point, the **origin** `O`, and a **direction** `D`. Every
point on it can be written as

```
P(t) = O + t·D
```

where `t` is a number. At `t = 0` we are at the origin; at `t = 1` we have
moved one whole `D` along; negative `t` is behind the origin, which we will
always ignore.

```cpp
struct Ray {
    Point origin;
    Vec3 direction;

    Point at(double t) const { return origin + direction * t; }
};
```

Writing points along the ray as numbers `t` is the key trick of ray tracing:
"where does the ray hit the sphere?" becomes "for which `t` is `P(t)` on the
sphere?", which is an equation we can solve. That's chapter 3.

## The camera

The camera is an **eye** (a point) and a **screen** (a rectangle in front of
the eye). We describe the screen by its bottom-left corner and two edge
vectors, `horizontal` (along the bottom edge) and `vertical` (up the left
edge). Then any spot on the screen is

```
lowerLeft + u·horizontal + v·vertical
```

with `u` and `v` between 0 and 1. The ray for that spot starts at the eye
and heads toward it:

```cpp
Ray rayThrough(double u, double v) const {
    Point onScreen = lowerLeft + horizontal * u + vertical * v;
    return {eye, onScreen - eye};
}
```

### Pointing the camera

We want to say "stand here, look there", not work out screen corners by
hand. `makeCamera(eye, target, fov, aspect)` does that. It builds three
perpendicular unit vectors, a little coordinate system for the camera:

```cpp
Vec3 forward = normalize(target - eye);               // where we look
Vec3 right = normalize(cross(forward, Vec3{0, 1, 0})); // perpendicular to forward and world-up
Vec3 up = cross(right, forward);                       // perpendicular to both
```

`right` is perpendicular to "forward" and to the world's up direction, so it
is level with the ground: the camera does not roll. Then `up` is squared off
to be perpendicular to both. If the camera looks down a little, its `up` tilts
back a little.

The screen sits one unit along `forward`. Its size sets the **field of view**,
how wide an angle the camera sees. If the vertical field of view is θ, the
top of the screen is at angle θ/2 above the center, and since the screen is
one unit away its half-height is `tan(θ/2)`:

```
          top of screen
         /|
        / |  tan(θ/2)
       /  |
  eye ●---+  center of screen
       1 unit
```

```cpp
double height = 2 * std::tan(fovDegrees * pi / 360);  // tan of half the angle, doubled
Vec3 horizontal = right * (height * aspect);
Vec3 vertical = up * height;
```

The screen's width is its height times the image's **aspect ratio**
(`width / height`, 640/360 here). If the screen's shape didn't match the
image's shape, every pixel would cover a stretched patch of the world and
circles would come out as ovals.

### From pixel to (u, v)

For pixel `(col, row)` we aim at the pixel's center, hence the `+ 0.5`:

```cpp
double u = (col + 0.5) / width;
double v = 1 - (row + 0.5) / height;
```

`v` is flipped because rows count down from the top of the image but `v`
counts up from the bottom of the screen. Forget the flip and the world comes
out upside down.

## The background

There is nothing in the scene yet, so every ray sees the background. We
color it by how steeply the ray points up or down. The `y` of the
*normalized* direction is −1 for straight down, 0 for level and 1 for
straight up:

```cpp
Color background(const Ray& ray) {
    double up = normalize(ray.direction).y;
    if (up < 0) return Color{0.5, 0.45, 0.4} * (1 + up);  // darker as the ray points more steeply down
    Color horizon{0.9, 0.95, 1.0}, zenith{0.35, 0.55, 0.9};
    double blend = std::sqrt(up);
    return horizon * (1 - blend) + zenith * blend;
}
```

`horizon * (1 - blend) + zenith * blend` is a **linear interpolation**
("lerp"): at `blend = 0` it is all horizon color, at 1 all zenith color, and
in between a mix. You will see this pattern again and again.

Notice the main loop doesn't know about any of this. It just asks
`trace(ray)` for a color. From now on, all the interesting work happens
inside `trace`.

## Exercises

1. Change the field of view from 30 to 60 degrees, then to 15. Why does the
   horizon move?
2. Move the eye up to `y = 5`. Where does the horizon go?
3. Replace `background` with one that shows the ray's direction as a color:
   `(normalize(d) + (1, 1, 1)) * 0.5`. Which way do x, y and z increase?
4. Set the target straight above the eye. What goes wrong, and why?
5. Make the camera roll, so the horizon is tilted by 20°.

<details>
<summary>Hint for 1</summary>

The horizon is where rays are level (`up = 0`). The camera looks about 7°
below level, so the level direction is 7° above the center of the view. A
wide field of view fits that angle into a small part of the screen, close to
the center. A narrow one pushes it toward the top edge, or past it.
</details>

<details>
<summary>Hint for 3</summary>

You'll need `operator+` with a `Vec3`, which exists. Red should grow to the
right, green upward, and blue should be dim everywhere because the rays point
along −z.
</details>

<details>
<summary>Hint for 4</summary>

`forward` and the world-up vector are parallel, and the cross product of
parallel vectors is zero. Normalizing a zero vector divides by zero, and the
result is NaN ("not a number"), which then spreads into every ray. A real
camera needs a fallback "up" for this case.
</details>

<details>
<summary>Hint for 5</summary>

Replace the world-up vector `(0, 1, 0)` in the cross product with a tilted
one, `(sin 20°, cos 20°, 0)`.
</details>
