# 6. A scene of many shapes

[Tutorial home](README.md) · Previous: [5. The Phong lighting model](05-phong.md) · Next: [7. Shadows](07-shadows.md)

So far `trace` knows about exactly one sphere. Real scenes have many objects
of different kinds. This chapter turns "the sphere" into "a list of shapes",
adds a second kind of shape (an infinite plane for the floor), and a second
light. The code is reorganized more than in any other step, but the ideas are
small.

![Blue, red and green balls standing on a gray floor under a pale sky](images/step06.png)

Program: [steps/06_scene.cpp](../../steps/06_scene.cpp) ·
Compare: `diff -u steps/05_phong.cpp steps/06_scene.cpp`

## One question for every shape

To draw a shape, the renderer needs to ask one question: *where does this ray
first hit you?* The answer must say everything the shading needs:

```cpp
struct Hit {
    double t;                  // how far along the ray
    Point point;               // the point that was hit
    Vec3 normal;               // unit length, pointing out of the surface
    const Material* material;  // what the surface there is made of
};
```

In C++, a family of types that answer the same question is an abstract base
class with a virtual function:

```cpp
class Shape {
public:
    virtual ~Shape() = default;
    virtual std::optional<Hit> intersect(const Ray& ray, double tMax) const = 0;
};
```

Each kind of shape derives from `Shape` and supplies its own `intersect`. The
renderer only ever talks to `Shape`, so adding a new kind of shape later
(chapter 10 adds triangles) needs no change to the renderer.

`tMax` says "only report hits closer than this". It's how the renderer finds
the nearest hit, explained below. `Sphere::intersect` is chapter 3's
`hitSphere`, now also checking `t < tMax` and filling in the `Hit`.

## Planes

A plane is a flat surface that goes on forever. Describe it by one point `Q`
on it and its unit normal `N`. A point `P` lies on the plane when the
direction from `Q` to `P` runs along the plane, which means it is
perpendicular to `N`:

```
(P − Q) · N = 0
```

Put in the ray, `P = O + t·D`, and solve for `t`:

```
(O + t·D − Q) · N = 0
t = (Q − O)·N / (D·N)
```

If `D·N` is zero, the ray runs parallel to the plane and never hits it (or
lies in it, which we can ignore).

```cpp
std::optional<Hit> intersect(const Ray& ray, double tMax) const override {
    double approach = dot(ray.direction, normal);
    if (std::abs(approach) < 1e-12) return std::nullopt;  // the ray runs parallel to the plane
    double t = dot(point - ray.origin, normal) / approach;
    if (t <= 0 || t >= tMax) return std::nullopt;
    return Hit{t, ray.at(t), normal, &material};
}
```

The normal is the same everywhere on a plane, which makes it the simplest
shape there is. The floor is `Plane({0, 0, 0}, {0, 1, 0}, floor)`: the
plane through the origin, facing up.

## The nearest hit

With several shapes, a ray can hit more than one. A ray aimed at the red ball
also hits the floor behind it. The one we see is the hit with the smallest `t`:

```cpp
std::optional<Hit> closestHit(const Scene& scene, const Ray& ray) {
    std::optional<Hit> closest;
    double tMax = kInfinity;
    for (const auto& shape : scene.shapes) {
        if (std::optional<Hit> hit = shape->intersect(ray, tMax)) {
            closest = hit;
            tMax = hit->t;
        }
    }
    return closest;
}
```

Each hit becomes the new `tMax`, so a later shape only reports a hit if it is
*nearer* than the best so far. Forget to update `tMax` and the last shape in
the list wins instead of the nearest; the
[debugging guide](../debugging.md#objects-show-through-each-other) shows what
that looks like. This loop tests every shape for every ray. The full program
avoids most of those tests with a
[bounding volume hierarchy](../how-it-works.md#bounding-volume-hierarchy-bvh).

## Which side are we looking at?

A sphere's outward normal always faces a ray coming from outside. A plane
can be seen from either side, though, and its normal faces only one way.
Seen from the back, the normal points away from the viewer and the lighting
comes out wrong. So `trace` flips the normal, if needed, to face the ray:

```cpp
if (dot(hit->normal, ray.direction) > 0) hit->normal = -hit->normal;
```

A positive dot product means the normal points the same way the ray travels,
so away from the eye.

## Several lights

The scene holds a list of lights, and `shade` (the old `phong`) adds up the
diffuse and specular terms over all of them. The ambient term is added only
once. A dim **fill light** on the right brightens the sides the main light
misses, the same trick photographers use.

```cpp
struct Scene {
    std::vector<std::unique_ptr<Shape>> shapes;
    std::vector<Light> lights;
};
```

`makeScene` builds the scene: the floor, three balls and two lights. The
shapes are owned by `std::unique_ptr`s, so they are deleted with the scene.

## What's missing

The balls float. Nothing in the picture says they touch the floor, because
there are no shadows. That's the next chapter, and it falls out of what we
have almost for free.

## Exercises

1. Make the floor a checkerboard of 1-unit squares in two colors.
2. The floor darkens toward the horizon. Why? (Hint: think about `N·L` for a
   floor point far away.) What could you change to brighten it?
3. Add a back wall: a plane at `z = −6` facing the camera.
4. Add a `Disk` shape: a plane, but only within a radius of a center point.
5. Count how many times `intersect` is called for the whole image. How does
   it grow with the number of shapes?

<details>
<summary>Hint for 1</summary>

Give `Plane` a second material. In `intersect`, after computing the hit point
`p`, pick the material by `(int(std::floor(p.x)) + int(std::floor(p.z))) % 2`.
`std::floor` matters: plain conversion to `int` rounds toward zero, which makes
the two squares on either side of `x = 0` the same color. Also mind the sign
of `%` for negative numbers.
</details>

<details>
<summary>Hint for 2</summary>

The light is above. A floor point far away sees the light nearly along the
floor, so the angle between the up-pointing normal and `L` approaches 90°
and `N·L` approaches 0. Raising the light or moving it farther away helps,
but never completely.
</details>

<details>
<summary>Hint for 4</summary>

Intersect the plane, then reject the hit if
`length(hit point − center) > radius`. Many shapes work this way: hit a
simpler surface, then check whether the point is inside the shape's
boundary. Triangles in chapter 10 are one more example.
</details>

<details>
<summary>Hint for 5</summary>

It is pixels × shapes for the camera rays alone: 640 × 360 × 4 ≈ 920,000
calls. With a million shapes it would be a million times that, which is why
real renderers use acceleration structures.
</details>
