# How the ray tracer works

This guide follows a single pixel from the camera to the final color, and
explains the math at each step. Each section links to the code that does that
step. You need to know what a vector, a dot product and a cross product are
([chapter 2 of the tutorial](build-your-own/02-camera.md#vectors) explains
them); the guide explains everything else. If you would rather build a ray
tracer yourself, one idea at a time, start with the
[build-your-own tutorial](build-your-own/README.md).

## 1. The idea

Light leaves a lamp, bounces around the scene, and a tiny fraction of it
reaches your eye. Simulating that directly is hopeless: almost all of the light
never reaches the eye. **Ray tracing runs the process backwards.** For each
pixel, we send a ray *from* the eye into the scene. We find the first surface
it hits and work out how much light reaches that point and is reflected back
toward the eye.

```
for each pixel:
    ray   = ray from the eye through the pixel
    hit   = nearest object the ray hits          (visibility)
    color = light arriving at hit, toward eye    (shading)
```

That loop is the whole program. Everything below fills in the details.

## 2. Rays

A ray is a starting point `O` (origin) and a direction `D`. Every point along
the ray is

```
P(t) = O + t·D        for t ≥ 0
```

`t` is how far along the ray we are. If `D` has length 1, `t` is the distance
from `O`. Asking whether a ray hits a shape becomes the question "for which `t`
is `P(t)` on the shape?" We keep the smallest positive answer.
→ [Ray.h](../src/geometry/Ray.h)

## 3. From pixel to ray: the camera

The scene file describes the camera as an eye point `e` looking through a
rectangular window, the *screen*. The screen is given by its lower-left
corner `l` and two edge vectors, `h` (horizontal) and `v` (vertical):

```
      l+v ┌───────────────────┐ l+h+v
          │          • s      │       s = l + u·h + w·v
          │         ╱         │       u, w ∈ [0, 1]
        l └────────╱──────────┘ l+h
                  ╱
                 e
```

For pixel `(x, y)` in an `m × n` image we aim at the pixel's center. We set
`u = (x + ½)/m` and `w = (y + ½)/n`, find the screen point `s`, and shoot the
ray `O = e`, `D = normalize(s − e)`.

The size of the screen compared with its distance from the eye sets the
**field of view**. A big screen close to the eye gives a wide-angle view, and
a small or distant one gives a telephoto view. Moving the eye back and
narrowing the view keeps the nearest object the same size but changes the
perspective. Far objects shrink less, so the row of posts looks squeezed:

![The same scene through a wide-angle camera close up (left) and a telephoto camera far away (right)](images/camera_fov.png)

The two pictures come from
[07_camera_wide.txt](../input/tutorial/07_camera_wide.txt) and
[08_camera_telephoto.txt](../input/tutorial/08_camera_telephoto.txt), which
differ only in the eye and screen lines.

This general form handles any camera position and orientation. If you
rotate, scale and move the eye, the screen, the lights and every object
together, the camera sees exactly the same picture. The test suite exploits
that: it moves each sample scene to random places and orientations and checks
that the image never changes. (`Scene::transformed` in
[Scene.cpp](../src/scene/Scene.cpp) does the moving.)
→ [Camera.h](../src/scene/Camera.h)

## 4. Hitting things

Each shape answers one question: the smallest `t` in some range `(tMin, tMax)`
where the ray touches it, or "no hit". The recipe is always the same. Write
the shape as an equation, substitute `P(t)`, and solve for `t`.

### Sphere

A sphere with center `C` and radius `r` is all points with `|P − C|² = r²`.
Substitute `P = O + tD` and let `oc = O − C`:

```
(D·D) t² + 2 (D·oc) t + (oc·oc − r²) = 0
```

That is a quadratic `at² + bt + c = 0`. The *discriminant* `b² − 4ac` tells the
story:

- **Negative:** no real roots, so the ray misses.
- **Zero:** the ray just grazes the sphere.
- **Positive:** two roots, where the ray enters and where it leaves. The
  smaller positive root is the visible one. If only the larger root is
  positive, the ray started inside the sphere.

The **normal** is the unit vector pointing straight out of the surface. We need
it for lighting. For a sphere it is `(P − C) / r`.
→ [Sphere.cpp](../src/geometry/Sphere.cpp); try [01_one_sphere.txt](../input/tutorial/01_one_sphere.txt)

### Plane

A plane through point `P₀` with normal `N` is all points with `(P − P₀)·N = 0`.
Substituting gives a linear equation:

```
t = (P₀ − O)·N / (D·N)
```

If `D·N = 0`, the ray runs parallel to the plane and never hits it.
→ [Plane.cpp](../src/geometry/Plane.cpp); try [04_shadows.txt](../input/tutorial/04_shadows.txt)

### Triangle

A triangle is a piece of a plane, so one approach is to intersect the plane
and then test whether the point is inside. We use the faster
**Möller–Trumbore** algorithm instead. Any point in the triangle's plane can be
written with *barycentric coordinates* `(u, v)`:

```
P = V₀ + u·(V₁ − V₀) + v·(V₂ − V₀)
```

The point is inside the triangle exactly when `u ≥ 0`, `v ≥ 0` and
`u + v ≤ 1`. Setting this equal to `O + tD` gives three linear equations in
`t`, `u` and `v`. Cramer's rule solves them with a few cross and dot products.
The code returns early as soon as `u` or `v` shows a miss.
→ [Triangle.cpp](../src/geometry/Triangle.cpp); try [09_triangles.txt](../input/tutorial/09_triangles.txt) and [10_tunnel.txt](../input/tutorial/10_tunnel.txt), then the meshes [island.txt](../input/gallery/island.txt), [knot.txt](../input/gallery/knot.txt) and [teapot.txt](../input/gallery/teapot.txt), thousands of triangles each, made by [generate_meshes.py](../tools/generate_meshes.py)

### Ellipsoid

An ellipsoid is a sphere stretched by different amounts along three axes. In
its own coordinate frame, with semi-axes `a`, `b` and `c`:

```
x²/a² + y²/b² + z²/c² = 1     ⇔     Xᵀ A X = 1,   A = diag(1/a², 1/b², 1/c²)
```

To rotate it, map world points into that frame with a rotation matrix `R`.
That gives `(X − C)ᵀ Q (X − C) = 1` with `Q = Rᵀ A R`. Substituting the ray
gives the same quadratic as for the sphere, with `Q` inserted into each dot
product.

The normal of a surface defined by an equation `f(X) = 0` is the *gradient*
`∇f`. For an ellipsoid, the gradient is `2Q(X − C)`. It is **not** `X − C`;
that shortcut only works for spheres. On an ellipsoid it puts the highlights
and the shading in the wrong places:

![Ellipsoids shaded with X − C as the normal (left, wrong) and with the gradient (right)](images/ellipsoid_normals.png)

The red ball has equal semi-axes, so it is a sphere and looks the same in
both pictures. Every stretched shape on the left has its shading and
highlights in the wrong place.

→ [Ellipsoid.cpp](../src/geometry/Ellipsoid.cpp); try [11_ellipsoids.txt](../input/tutorial/11_ellipsoids.txt), then [penguins.txt](../input/gallery/penguins.txt), built only from rotated ellipsoids

### Working in the shape's own frame

The ellipsoid shows a trick that the remaining shapes rely on. A cylinder is
easy to describe standing on the origin along the z axis: `x² + y² = r²`. A
cylinder lying at an angle somewhere else is not. So instead of moving the
shape's equation into the world, move the *ray* into the shape's frame:
subtract the shape's origin, then rotate. Solve the easy problem there, and
rotate the normal back to the world afterward.

The frame only rotates and shifts, without stretching, so lengths are the
same in both frames. The `t` found in the shape's frame is the right `t` in
the world too.
→ [LocalFrame.h](../src/geometry/LocalFrame.h)

![A torus, cylinders, a cone, boxes and a sphere on a reflective floor](images/shapes.png)

### Cylinder

In its own frame the cylinder runs from `z = 0` to `z = h`. Its curved side is
`x² + y² = r²`: the sphere's equation with the `z` terms dropped. Substituting
the ray gives a quadratic again. The solution describes an infinitely long
cylinder, so a root only counts if its `z` is between `0` and `h`.

The ends are disks: intersect the planes `z = 0` and `z = h`, and keep a hit
only if `x² + y² ≤ r²` there. The visible hit is the nearest of the three
surfaces.

The normal depends on which surface the point is on. Comparing "exactly on the
side" would fail, because the hit point is only accurate to rounding, so the
code picks the surface the point is *closest* to. On the side the normal
points straight out from the axis, `(x, y, 0) / r`. On the ends it points
along the axis.
→ [Cylinder.cpp](../src/geometry/Cylinder.cpp); try [12_cylinders.txt](../input/tutorial/12_cylinders.txt)

### Cone

A cone with base radius `r` at `z = 0` and its tip at `z = h` narrows steadily:
at height `z` its radius is `k (h − z)`, with `k = r / h`. Squaring both sides
gives

```
x² + y² = k² (h − z)²
```

Substituting the ray gives one more quadratic. Two details make cones
interesting:

- The equation describes a **double cone**, two cones joined tip to tip like
  an hourglass, because squaring forgets the sign. The check `0 ≤ z ≤ h`
  throws the upper half away.
- When the ray is parallel to the cone's slanted side, the `t²` coefficient
  is zero and the quadratic becomes linear. The solver in
  [Polynomial.cpp](../src/math/Polynomial.cpp) handles that case.

The side's normal is the gradient of `x² + y² − k² (h − z)²`, which is
`(x, y, k² (h − z))` after dividing by 2. At the very tip it is zero, since no
single direction is "out" at a point; the code points it along the axis.
→ [Cone.cpp](../src/geometry/Cone.cpp); try [13_cones.txt](../input/tutorial/13_cones.txt)

### Box

A box is where three **slabs** overlap. A slab is the space between two
parallel planes, such as `−eₓ ≤ x ≤ eₓ`. Along the ray, each slab is one
interval of `t`, from where the ray enters it to where it leaves. The ray is
inside the box where all three intervals overlap:

```
tNear = the largest of the three entry values
tFar  = the smallest of the three exit values
hit if tNear ≤ tFar
```

This is the same test the BVH (section 10) uses for its bounding boxes. The
normal is along the axis on which the point is farthest out, relative to the
box's size on that axis.
→ [Box.cpp](../src/geometry/Box.cpp); try [14_boxes.txt](../input/tutorial/14_boxes.txt)

### Torus

A torus is a doughnut: all points at distance `r` (the tube radius) from a
circle of radius `R` (the ring radius). With the ring around the z axis, a
point's distance from the axis is `ρ = √(x² + y²)`, and it is on the torus
when `(ρ − R)² + z² = r²`. Expanding that, moving the one term with `ρ`
to its own side and squaring again removes the square root:

```
(x² + y² + z² + R² − r²)² = 4R² (x² + y²)
```

Substituting the ray now gives a **quartic**, a polynomial of degree 4 in `t`.
That fits the shape: a straight line can pass through a doughnut's tube up
to four times.

Quartics can be solved exactly (Ferrari found how in the 1540s). The steps
are to shift `t` to remove the `t³` term, solve a helper cubic, and split the
quartic into two quadratics. That chain of formulas is much less forgiving of
rounding error than the quadratic formula, so the code takes three
precautions:

- **Start close.** The torus fits inside a sphere of radius `R + r`. The ray
  first jumps to where it enters that sphere, which keeps the numbers small.
  It also skips the quartic for rays that miss the sphere entirely.
- **Use natural units.** The coefficients involve fourth powers of lengths,
  so a torus 10 times larger has coefficients 10,000 times larger, and a
  solver's "close enough to zero" test would mean something different at
  every size. Measuring lengths in units of `R` makes the ring radius always
  1, whatever the scene's scale.
- **Polish the roots.** Each root gets a few steps of Newton's method on the
  original polynomial. That fixes the last digits that the formulas lose.

The normal points from the nearest point on the center circle to the surface
point. The nearest point on the circle is straight out from the axis:
`R · (x, y, 0) / ρ`.
→ [Torus.cpp](../src/geometry/Torus.cpp), [Polynomial.cpp](../src/math/Polynomial.cpp); try [15_torus.txt](../input/tutorial/15_torus.txt)

## 5. The nearest hit

To find what a ray sees, ask every object for its hit and keep the smallest
`t`. Passing the best `t` so far as `tMax` lets each later object give up
early. Section 10 shows how to avoid asking every object.

Two objects can be hit at exactly the same `t`: a ray through the edge two
triangles share, or the spot where a box rests on the floor. Then the object
listed first in the scene file wins. Without a fixed rule the winner would
depend on the order the objects are tested in, and the BVH of section 10
tests them in a different order from the plain loop, so turning it on would
change a few pixels.
→ `Scene::closestHit` in [Scene.cpp](../src/scene/Scene.cpp)

## 6. Lighting: the Phong model

At the hit point `P` we know the following:

| Symbol | Meaning |
| --- | --- |
| `N` | Unit normal of the surface. We flip it to face the ray, so either side of a triangle can be lit. |
| `L` | Unit vector from `P` toward the light |
| `V` | Unit vector from `P` back toward the eye, which is `−D` |
| `kd`, `ka`, `ks`, `n` | The material: diffuse color, ambient color, specular strength, shininess |

The Phong reflection model adds three terms for each light of intensity `I`:

```
color = ka·Ia                           ambient
      + kd·I·max(0, N·L)                diffuse
      + ks·I·max(0, N·H)ⁿ               specular,  H = normalize(L + V)
```

![A sphere lit by ambient light only, ambient and diffuse, and all three terms](images/lighting_terms.png)

- **Ambient** fakes all the light that bounces around the room. It is a
  constant, so surfaces facing away from the light are not pitch black.
- **Diffuse** follows *Lambert's cosine law*: a surface tilted away from the
  light receives the same light spread over more area. That makes it dimmer by
  the cosine of the angle, which is the dot product `N·L`. Diffuse light looks
  the same from every viewing direction. Matte paper and chalk are almost
  purely diffuse.
- **Specular** is the shiny highlight. `H` is the *half-vector*, halfway
  between the directions to the light and to the eye. When `N` lines up with
  `H`, the surface acts like a mirror reflecting the light into the eye.
  Raising that cosine to a power `n` makes the highlight small and sharp for
  large `n` (polished plastic, `n ≈ 100`) or broad for small `n`. Using `H`
  rather than the mirror direction is Blinn's variant of the model.

![Five spheres with specular exponents 3, 12, 50, 200 and 800](images/shininess.png)

Colors are RGB triples. Multiplying them component by component filters light:
a red surface `(1, 0, 0)` under white light `(1, 1, 1)` reflects `(1, 0, 0)`.
→ `localIllumination` in [Renderer.cpp](../src/render/Renderer.cpp); try [02_lighting_terms.txt](../input/tutorial/02_lighting_terms.txt) and [03_shininess.txt](../input/tutorial/03_shininess.txt)

## 7. Shadows

A point is in shadow if something blocks the light. To find out, send a
**shadow ray** from `P` toward the light and ask whether it hits anything
*before reaching the light*. The last part matters. An object behind the light
cannot cast a shadow, so the search is limited to `t` less than the distance
to the light.

If `N·L ≤ 0`, the light is behind the surface, and the object shadows itself.
No shadow ray is needed.

![Floating balls without shadow rays (left) and with them (right)](images/shadows.png)

**Shadow acne.** Computers store `P` with rounding error, so it can end up a
hair *inside* the surface. A shadow ray starting there immediately hits the
surface it is on, and the image fills with black speckles. The fix is to start
secondary rays a tiny distance `ε` off the surface, along the normal.
→ [Ray.h](../src/geometry/Ray.h), `offsetFromSurface` in [Renderer.cpp](../src/render/Renderer.cpp); try [04_shadows.txt](../input/tutorial/04_shadows.txt) and [05_two_lights.txt](../input/tutorial/05_two_lights.txt)

## 8. Reflections: where recursion comes in

A mirror shows whatever a ray bouncing off it would see. So for a reflective
surface we **trace another ray** in the mirror direction:

```
R = D − 2(D·N)N
color = (1 − k)·localColor + k·traceRay(P, R)       k = reflectivity
```

`traceRay` calling itself is what made Turner Whitted's 1980 ray tracer
special. Recursion gives reflections of reflections for free. A depth limit
(`-d`, default 5) stops two facing mirrors from recursing forever. Each
extra bounce allowed adds another copy of the scene between two mirrors:

![Objects between two facing mirrors, rendered with a limit of 1, 3 and 20 bounces](images/mirrors.png)
→ `traceRay` in [Renderer.cpp](../src/render/Renderer.cpp); try [06_mirrors.txt](../input/tutorial/06_mirrors.txt)

## 9. From colors to pixels

### Anti-aliasing

One ray per pixel asks the yes-or-no question "is the object at the pixel's
center?" That makes edges jagged ("jaggies"). With `-a N` we trace an `N × N`
grid of rays spread across each pixel and average them. An edge pixel half
covered by an object then gets a color halfway between the object and the
background.

### Writing the image

Color channels are computed as real numbers, nominally 0–1. Bright spots can
exceed 1, so we clamp them and scale to bytes 0–255. That gives three bytes
per pixel, row by row from the top: the raw image.

To save it as a PNG, the rows go inside a *zlib stream*, and the stream goes
inside *chunks*. Each chunk has a length, a four-letter type and a CRC-32
checksum. A PNG file is an 8-byte signature, then an `IHDR` chunk (the size
and pixel format), an `IDAT` chunk (the pixels) and an `IEND` chunk. Real
encoders compress the pixels with DEFLATE. To keep the code short, this one
uses DEFLATE's uncompressed "stored" blocks, so a file is about as large as
the raw pixels, but it opens in any image viewer or browser.

→ [Image.cpp](../src/image/Image.cpp), [Png.cpp](../src/image/Png.cpp)

## 10. Making it fast

### Bounding volume hierarchy (BVH)

Testing every ray against every object costs `rays × objects`. With 2,500
spheres and a million pixels, plus shadow rays, that is billions of
intersection tests.

A **BVH** is a tree of boxes. The root box contains everything. Each node
splits its objects into two groups, each with its own smaller box, down to
leaves of at most four objects. Testing a ray against a box is cheap (the
*slab test* in [AABB.h](../src/geometry/AABB.h)). If a ray misses a box, it skips
everything inside, so a typical ray visits about `log₂(N)` boxes instead of
`N` objects.

Two further tricks help:

- **Nearer child first.** The traversal visits the child box nearer the ray
  first. Once it finds a hit at distance `t`, any box farther than `t` is
  skipped.
- **Early exit for shadows.** Shadow rays stop at the *first* hit they find,
  because any hit means the point is in shadow.

The tree is built by sorting objects along the box's longest axis and
splitting at the median. On `input/bench/many_spheres.txt` it makes
rendering about 35× faster than testing every ray against every sphere.
→ [BVH.cpp](../src/accel/BVH.cpp)

### Threads

Every pixel is computed independently of every other, which makes ray tracing
"embarrassingly parallel". Each thread repeatedly takes the next unrendered row
from a shared counter. Rows full of reflections take longer than empty ones,
and this scheme balances the work automatically. The image is identical
whatever the thread count, and a test checks that.
→ `render` in [Renderer.cpp](../src/render/Renderer.cpp)

## Further reading

[further-reading.md](further-reading.md) lists books, free online material
and the original papers, with notes on what each is good for. To build a ray
tracer of your own from scratch, follow the
[build-your-own tutorial](build-your-own/README.md). Terms are defined in the
[glossary](glossary.md).
