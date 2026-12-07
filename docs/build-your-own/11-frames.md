# 11. Shapes in their own frames

[Tutorial home](README.md) · Previous: [10. Triangles](10-triangles.md) · Next: [12. Gamma](12-gamma.md)

A box whose edges run along x, y and z is easy to hit: each face is a plane
like `x = 1`. Turn the box and every face becomes a slanted plane, and the
math gets messy. There's a better way: leave the box alone and turn the ray
instead. This chapter builds a *frame* that can be placed and turned, and
puts a box and an ellipsoid on it.

![A wooden crate turned at an angle stands at the right, and a cream-colored egg lies on its side in front, both shaded, shadowed and reflected like everything else](images/step11.png)

Program: [steps/11_frames.cpp](../../steps/11_frames.cpp) ·
Compare: `diff -u steps/10_triangles.cpp steps/11_frames.cpp`

## Turning a vector

Turning a vector about the z axis moves its x and y and leaves z alone. It's
the 2D rotation you may know from trigonometry, by an angle `a`:

```
x' = x·cos a − y·sin a
y' = x·sin a + y·cos a
z' = z
```

Turning about x or y works the same way, on the other two coordinates. A
positive angle turns the way the fingers of your right hand curl when your
thumb points along the axis (the **right-hand rule**): about y, from z
toward x, which is counterclockwise seen from above.

Any orientation can be reached with three turns, one about each axis. The
order matters (exercise 1), so `turn` always does x, then y, then z:

```cpp
Vec3 turn(Vec3 v, Vec3 degrees) {
    const double radians = 3.14159265358979323846 / 180;
    double c = std::cos(degrees.x * radians), s = std::sin(degrees.x * radians);
    v = {v.x, c * v.y - s * v.z, s * v.y + c * v.z};
    c = std::cos(degrees.y * radians), s = std::sin(degrees.y * radians);
    v = {c * v.x + s * v.z, v.y, -s * v.x + c * v.z};
    c = std::cos(degrees.z * radians), s = std::sin(degrees.z * radians);
    v = {c * v.x - s * v.y, s * v.x + c * v.y, v.z};
    return v;
}
```

## A frame

A **frame** is a coordinate system of the shape's own: an origin, and three
axes that are unit vectors at right angles to each other. Turning the world's
x, y and z axes gives the frame's axes:

```cpp
struct Frame {
    Point origin;
    Vec3 x, y, z;  // the frame's axes, in world coordinates

    Frame(Point o, Vec3 degrees)
        : origin(o), x(turn({1, 0, 0}, degrees)), y(turn({0, 1, 0}, degrees)), z(turn({0, 0, 1}, degrees)) {}

    Vec3 toLocal(Vec3 v) const { return {dot(v, x), dot(v, y), dot(v, z)}; }
    Ray toLocal(const Ray& ray) const { return {toLocal(ray.origin - origin), toLocal(ray.direction)}; }
    Vec3 toWorld(Vec3 v) const { return x * v.x + y * v.y + z * v.z; }
};
```

The two conversions are each other's opposite:

- **Frame to world:** a vector that goes `(a, b, c)` in the frame goes `a`
  along the frame's x axis, `b` along its y axis and `c` along its z axis.
  Adding those up gives it in the world.
- **World to frame:** how far a vector goes along each of the frame's axes is
  its dot product with that axis. That works because the axes are unit
  vectors at right angles, so each dot product picks out one part and
  ignores the other two.

A point is converted like a vector from the frame's origin, which is why
`toLocal` subtracts `origin` from the ray's origin but not from its
direction.

## The same t

Turning and moving don't stretch anything, so a ray in the frame covers the
same distance as the ray in the world. The `t` at which the local ray hits
the shape is the `t` of the world ray's hit: there is no need to convert it
back. The hit point comes straight from the world ray, and only the normal,
which was found in the frame, needs turning back with `toWorld`.

Every shape in its frame then follows the same pattern:

1. Convert the ray into the frame.
2. Solve the simple, untilted problem.
3. Turn the normal back into the world.

## The box

In its frame, a box `size` across is the space between `−half` and `+half`
on each axis, where `half` is half the size. Each pair of opposite faces
bounds a **slab**. Along the ray, a slab is one stretch of `t`, from where
the ray crosses one face to where it crosses the other. The ray is inside
the box where all three stretches overlap:

```
            tLow   tHigh
   x slab:    ├──────┤
   y slab:       ├───────┤
   z slab:  ├────────────────┤
   inside:       ├───┤
               tNear tFar
```

So the ray enters the box at the latest of the three entries (`tNear`), and
leaves at the earliest of the three exits (`tFar`). If `tNear > tFar`, the
stretches don't overlap and the ray misses:

```cpp
double tLow = (-extent[i] - origin[i]) / direction[i];  // the -extent face
double tHigh = (extent[i] - origin[i]) / direction[i];  // the +extent face
Vec3 lowNormal = -axes[i], highNormal = axes[i];
if (tLow > tHigh) {  // the ray runs toward -extent: it meets +extent first
    std::swap(tLow, tHigh);
    std::swap(lowNormal, highNormal);
}
if (tLow > tNear) tNear = tLow, nearNormal = lowNormal;
if (tHigh < tFar) tFar = tHigh, farNormal = highNormal;
if (tNear > tFar) return std::nullopt;  // the stretches don't overlap: a miss
```

The normal is the axis of the face the ray crossed last on the way in. A ray
parallel to a slab never crosses it: it is either always inside it or never.
A ray starting inside the box, as a ray inside a glass box will in
chapter 14, only meets the far side, at `tFar`.

## The ellipsoid

An ellipsoid is a sphere stretched by different amounts along its three
axes. In its frame, with radii `a`, `b` and `c`, it is

```
x²/a² + y²/b² + z²/c² = 1
```

Divide every x by `a`, every y by `b` and every z by `c`, and that becomes
the equation of a sphere of radius 1. Squash the ray's origin and direction
the same way, and the point at `t` on the squashed ray is the squashed point
at `t` on the real one. So the ray hits the ellipsoid at the same `t` at
which the squashed ray hits the unit sphere, and chapter 3's quadratic finds
it:

```cpp
Ray local = frame.toLocal(worldRay);
Vec3 o = divide(local.origin, radii), d = divide(local.direction, radii);
double a = dot(d, d);
double halfB = dot(o, d);
double c = dot(o, o) - 1;
```

The normal is not "out from the center", as on a sphere. Think of the egg
lying on its side. Halfway from the middle to one end, the top of the shell
faces mostly upward, 22° from straight up, but the direction out from the
center already leans 40° toward the end. The normal is the direction in which
the equation's left side grows fastest, its **gradient**:
`(x/a², y/b², z/c²)`. The squashed point is `(x/a, y/b, z/c)`, so the normal
divides by the radii once more:

```cpp
Vec3 normal = normalize(divide(divide(p, radii), radii));
```

Using the point itself, as for a sphere, gives a normal that leans too far
toward the ends, and the shading and highlights land in the wrong places.

## Resting on the floor

The crate is turned 40° about the vertical, which leaves its bottom face flat,
so its center is half its height above the floor. The egg is longest along
its own x axis and turned 40° about the vertical, so it lies on its side with
its center one short radius up:

```cpp
scene.shapes.push_back(std::make_unique<Box>(Point{2.9, 0.4, -0.6}, Vec3{0.8, 0.8, 0.8}, Vec3{0, 40, 0}, wood));
scene.shapes.push_back(
    std::make_unique<Ellipsoid>(Point{0.6, 0.28, 2.3}, Vec3{0.4, 0.28, 0.28}, Vec3{0, 40, 0}, shell));
```

## In the full program

[LocalFrame.h](../../src/geometry/LocalFrame.h) is this frame, with the
conversions stored as a 3 × 3 matrix ([Mat3.h](../../src/math/Mat3.h)). It
can be made in two ways: from three angles, turning about x, then y, then z,
as here (ellipsoids, boxes and rectangles), or from a single axis, for shapes
that are round about it (cylinders, cones, disks, capsules and tori). The
scene file gives the angles in the same order
([the format](../scene-format.md#rotations)).
[How it works](../how-it-works.md#working-in-the-shapes-own-frame) explains
each shape. The tutorial scenes from
[11_disks_and_rectangles.txt](../../input/tutorial/11_disks_and_rectangles.txt)
to [17_torus.txt](../../input/tutorial/17_torus.txt) show them, with boxes
in [12_boxes.txt](../../input/tutorial/12_boxes.txt) and ellipsoids in
[13_ellipsoids.txt](../../input/tutorial/13_ellipsoids.txt).

## Exercises

1. With two calls to `turn`, turn the vector `(1, 0, 0)` a quarter turn about
   x and then a quarter turn about y. Then start again, about y first and x
   second. Do you get the same vector? Try it with a book, too.
2. **On an edge.** Balance the crate on one of its edges with `{45, 0, 0}`.
   How high must its center be? Then balance it on a corner.
3. **A disk.** In its frame, a disk is the part of the plane `y = 0` within
   `radius` of the origin. Write a `Disk` shape on a `Frame`.
4. **A cylinder.** In its frame, the side of a cylinder is `x² + z² = r²`,
   for `y` between `−height/2` and `height/2`. Add it, and close the ends
   with two disks.
5. **A quick test first.** Converting the ray costs several dot products.
   Before doing that, test the world ray against a sphere around the shape,
   and give up if it misses. What radius does that sphere need for a box?
   For an ellipsoid?

<details>
<summary>Hint for 1</summary>

x first gives `(0, 0, −1)`, and y first gives `(0, 1, 0)`. Turns about
different axes don't *commute*: the order changes the result. That's why `turn` and the full program's scene file both
fix the order, x then y then z.
</details>

<details>
<summary>Hint for 2</summary>

Turned 45° about x, the crate's lowest point is an edge, `half · √2` below
the center: put the center at `0.4 · 1.414 = 0.566`. To stand it on a corner,
turn the long diagonal upright with `{45, 0, 35.26}` (35.26° is the angle
whose tangent is `1/√2`); the center is then `half · √3 = 0.693` up.
</details>

<details>
<summary>Hint for 3</summary>

Like the plane from chapter 6, but in the frame: `t = −origin.y / direction.y`,
then check `x² + z² ≤ radius²` at that `t`. The normal is the frame's `y`
axis. A disk is flat, so `trace` flips the normal toward the ray as usual.
</details>

<details>
<summary>Hint for 4</summary>

Leave `y` out of the sphere's quadratic: `a = dx² + dz²`,
`halfB = ox·dx + oz·dz`, `c = ox² + oz² − r²`. Of the two roots, keep the
nearest one whose `y` is within the height. The normal at `(x, y, z)` is
`(x, 0, z) / r`. If `a` is 0, the ray runs along the axis and never meets
the side.
</details>

<details>
<summary>Hint for 5</summary>

The sphere has to hold the whole shape, so its radius is the distance from
the center to the farthest point: `length(half)` for a box, and the largest
of the three radii for an ellipsoid. The full program goes further and puts
every shape in a [BVH](../how-it-works.md#bounding-volume-hierarchy-bvh), so
most rays never reach a shape's own test at all.
</details>
