# Debugging a ray tracer

A ray tracer's bugs are unusually visible: the picture is wrong in a way you
can see. That's good news, because the *way* it is wrong usually points
straight at the cause. This guide starts with general techniques, then lists
common symptoms, what they look like and what causes them.

The pictures come from the [tutorial's step programs](build-your-own/README.md)
with one deliberate mistake each. In every pair, the left image has the bug
and the right one is correct.

## Techniques

### Make the scene smaller

Remove everything but the one object that looks wrong, and one light. If the
bug goes away, add things back one at a time. Render small, so each try takes
a fraction of a second. In the full program, `-r` overrides the size; keep the
scene's shape, such as `-r 160x90` for a 16:9 scene, or the picture stretches.

### Use the render modes

The full program can switch off parts of the renderer with `-m`:

| Mode | Shows | Tells you |
| --- | --- | --- |
| `flat` | Each object's color, no lighting | Whether the right objects are hit, in the right places. If this is wrong, the bug is in the camera or an `intersect`. |
| `normals` | The surface normal as a color: red = +x, green = +y, blue = +z | Whether normals are right. A sphere should shade smoothly through all the colors; a flat face should be one color. |
| `depth` | Distance from the eye as gray: near is white | Whether `t` is right, and which object is in front. |
| `local` | Phong lighting, no shadows or reflections | Whether the lighting math is right on its own. |
| `full` | Everything | |

![input/gallery/shapes.txt rendered in flat, local, full, normals and depth modes](images/render_modes.png)

Work through them in that order. The first mode that looks wrong tells you
which stage has the bug. In your own ray tracer, add the same modes: each is
a few lines in `trace`. For example, the normals mode is

```cpp
return (hit->normal + Color{1, 1, 1}) * 0.5;
```

### Trace one pixel

Find the pixel coordinates of something wrong (most image viewers show them),
and add a check in the pixel loop:

```cpp
const bool debug = (col == 312 && row == 140);
```

Pass `debug` down to `trace` and print the ray, each hit's `t`, normal and
material, and each term of the lighting. Numbers that are NaN, negative where
they shouldn't be, or far larger than 1 stand out.

### Check what should always be true

Some things must hold for every hit, and an `assert` catches the first
violation instead of letting it smear across the picture:

```cpp
assert(std::abs(length(hit.normal) - 1) < 1e-9);  // normals have unit length
assert(hit.t > 0 && hit.t < tMax);                  // hits are in range
assert(!std::isnan(color.x));                       // no NaN colors
```

### Let the compiler help

Build with warnings (`-Wall -Wextra`) and, while debugging, with the
sanitizers, which catch out-of-bounds access, use of freed memory and
undefined behavior such as overflowing conversions:

```sh
c++ -std=c++17 -g -fsanitize=address,undefined -o step10 steps/10_triangles.cpp
```

In the full program, the `debug` preset does this
(`cmake --preset debug && cmake --build --preset debug`).

## Symptoms

### The image is all black

- **The camera points away from the scene.** Swap in a background that shows
  the ray direction as a color (chapter 2, exercise 3). If that looks right,
  the rays are fine and nothing is being hit.
- **Every hit is rejected.** A sign error in an `intersect`, such as accepting
  only `t < 0`. Render in `flat` mode, or return a fixed color for any hit.
- **The lights are inside an object**, so every shadow ray is blocked. Try
  turning shadows off.
- **A color is NaN.** NaN spreads through every calculation it touches. Look
  for `normalize` of a zero vector and `sqrt` of a negative number.

### The picture is upside down

![Left: the scene upside down, with the floor at the top. Right: correct](images/bug_flip.png)

Image rows count down from the top; the camera's `v` counts up from the
bottom. Convert with `v = 1 - (row + 0.5) / height`
([chapter 2](build-your-own/02-camera.md#from-pixel-to-u-v)). Mirrored left to
right instead? Then the camera's `right` vector points left: check the order
in `cross(forward, up)`.

### Circles come out as ovals

![Left: everything stretched sideways. Right: correct](images/bug_stretch.png)

The screen's shape doesn't match the image's. The screen width must be its
height times `width / height`. Note that this is a *floating-point* division:
`640 / 360` in integers is 1.

Spheres near the edges of a wide-angle view look stretched outward even when
the aspect ratio is right. That's real perspective distortion, the same as in
a wide-angle photo. A narrower field of view reduces it.

### Surfaces are covered in speckles or stripes

![Left: dark speckles and stripes on every surface. Right: correct](images/bug_acne.png)

This is **shadow acne**. Shadow rays start exactly at the hit point, which
rounding errors put slightly inside the surface about half the time, and then
hit the surface they started on. Start them a tiny step off the surface
along the normal ([chapter 7](build-your-own/07-shadows.md#shadow-acne-and-the-epsilon)).
The same goes for reflected rays: if mirrors look speckled but shadows don't,
the bounced ray is missing its offset.

If the speckles are only on the dark side of objects, or the offset is
there, check that the normal used for the offset faces the ray. Pushing the
point along a normal that points into the object makes things worse.

### Objects show through each other

![Left: the pyramid's back faces show through its front, and the mirror ball covers the red ball. Right: correct](images/bug_order.png)

The nearest hit isn't winning. Usually `closestHit` forgets to shrink `tMax`
after each hit, so whichever shape comes *last* in the list wins. A ball
covered by one behind it, or a model showing its inside, is the giveaway
([chapter 6](build-your-own/06-scene.md#the-nearest-hit)). A shape's
`intersect` returning the far root instead of the near one causes the same
thing for a single shape.

### The lit side is dark and the dark side is lit

![Left: the ball is black except a thin rim at the bottom right. Right: lit from the upper left as it should be](images/bug_normals.png)

The normal points into the shape instead of out of it: here,
`center − point` instead of `point − center`. Renderers that flip normals
to face the ray, as the tutorial does from chapter 6, hide this bug for
lighting. It still shows up in anything that depends on which side is
outside, such as refraction.

### Bright spots turn dark or strangely colored

![Left: the highlight on the red ball is a dark teal blot. Right: a white highlight](images/bug_wrap.png)

Values above 1 were converted to bytes without clamping. 1.2 × 256 is 307,
and as a byte that wraps around to 51, so the brightest parts of the picture
become dark. Each channel wraps separately, so colors change too. Clamp to 0–1
before converting ([chapter 1](build-your-own/01-image.md#pixels-and-colors)).

### Everything is washed out, or lighting has hard edges

A vector in a dot product isn't unit length. `N·L` is the cosine of the angle
only when both are unit vectors. If `L` is the full vector to a light 50 units
away, the "cosine" can be 50 and everything clips to white. Normalize
directions before using them in lighting.

### Highlights appear on the dark side

The specular term is added even when the light is behind the surface (`N·L ≤
0`). Skip the light entirely in that case.

### Shadows where nothing blocks the light

- **The shadow ray has no length limit,** so objects *beyond* the light cast
  shadows. Limit it to the light's distance
  ([chapter 7](build-your-own/07-shadows.md#shadow-rays)).
- **The shadow ray points the wrong way:** `point − light` instead of
  `light − point`.

### An object behind the camera appears in the picture

`intersect` accepts negative `t`. Hits behind the ray's origin must be
rejected ([chapter 3](build-your-own/03-sphere.md#which-root)).

### The program never finishes, or crashes deep inside `trace`

Reflections recurse without a depth limit. Two mirrors facing each other
then bounce a ray forever, until the call stack overflows. Pass a depth along
and stop at a maximum ([chapter 8](build-your-own/08-reflections.md#stopping)).

### Edges are jagged

That's aliasing, not a bug: one ray per pixel can't show an edge that cuts
through a pixel. Trace several rays per pixel and average them
([chapter 9](build-your-own/09-antialiasing.md)).

### It's slow

Measure before guessing. Count the rays per image and time the render; the
full program prints its rays per second. Common causes are testing every shape for every ray
(use a [BVH](how-it-works.md#bounding-volume-hierarchy-bvh)), many samples
per pixel combined with deep reflections, and building without optimization
(`-O2`).
