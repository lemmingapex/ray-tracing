# Glossary

The terms used in this repository's documentation, in alphabetical order.
Links go to where each idea is explained in full: chapters of the
[build-your-own tutorial](build-your-own/README.md) and sections of
[how it works](how-it-works.md).

### Aliasing

Errors that appear when a continuous picture is sampled at separate points
(pixels). Detail finer than the sample spacing turns into something else:
stair-stepped edges ([jaggies](#jaggies)) or shimmering patterns (moiré).
→ [Chapter 9](build-your-own/09-antialiasing.md#why-aliasing)

### Ambient light

A constant amount of light added everywhere, standing in for light that has
bounced around the scene. It keeps surfaces that no light reaches directly
from being black. One of the three terms of the [Phong model](#phong-reflection-model).
→ [Chapter 5](build-your-own/05-phong.md#ambient)

### Anti-aliasing

Reducing [aliasing](#aliasing), here by tracing several rays per pixel and
averaging their colors. Also called supersampling.
→ [Chapter 9](build-your-own/09-antialiasing.md)

### Aspect ratio

An image's width divided by its height. The camera's screen must have the
same aspect ratio as the image, or the picture is stretched.
→ [Chapter 2](build-your-own/02-camera.md#pointing-the-camera)

### Barycentric coordinates

Two numbers `(u, v)` that locate a point within a triangle as
`A + u·(B − A) + v·(C − A)`. The point is inside when `u ≥ 0`, `v ≥ 0` and
`u + v ≤ 1`. Used for the ray–triangle test and for blending values across a
triangle. → [Chapter 10](build-your-own/10-triangles.md#points-inside-a-triangle)

### Blinn–Phong

A variant of the [Phong model](#phong-reflection-model) whose highlight uses
`N·H`, where `H` is the unit vector halfway between the directions to the
light and to the eye. The full program uses it.
→ [How it works §6](how-it-works.md#6-lighting-the-phong-model)

### Bounding box

The smallest box, with sides parallel to the axes, that contains a shape.
Testing a ray against a box is cheap, and a ray that misses the box misses
everything inside it. Also called an AABB (axis-aligned bounding box).

### Bounding volume hierarchy (BVH)

A tree of [bounding boxes](#bounding-box): each box contains the boxes, or
shapes, below it. A ray skips any branch whose box it misses, so it only tests
the shapes near its path. It turns "test every shape" into roughly "test a
few dozen". → [How it works §11](how-it-works.md#bounding-volume-hierarchy-bvh)

### Camera ray

A ray from the eye through a pixel; also called a primary ray. All other
rays ([shadow rays](#shadow-ray), reflected rays) start where a camera ray hit
something. → [Chapter 2](build-your-own/02-camera.md)

### Caustic

A bright pattern made where glass, water or a curved mirror focuses light,
such as the spot of light under a glass of water. Following it needs rays
traced from the lights, as in [path tracing](#path-tracing); a Whitted ray
tracer can't. → [Chapter 14](build-your-own/14-glass.md#glass-shadows)

### Cross product

`a × b`: a vector perpendicular to both `a` and `b`, with length
`|a||b| sin θ`. Its direction follows the right-hand rule. Used to build the
camera's axes and to find a triangle's [normal](#normal).
→ [Chapter 2](build-your-own/02-camera.md#vectors)

### Diffuse reflection

Light scattered equally in all directions by a matte surface, so its
brightness doesn't depend on where you look from. Its strength follows
[Lambert's cosine law](#lamberts-cosine-law).
→ [Chapter 4](build-your-own/04-diffuse.md)

### Discriminant

The part under the square root in the quadratic formula, `b² − 4ac`. Negative
means no solutions: the ray misses the sphere.
→ [Chapter 3](build-your-own/03-sphere.md#the-math)

### Dot product

`a·b = aₓbₓ + a_yb_y + a_zb_z`. For unit vectors, it is the cosine of the
angle between them. Its sign says whether two vectors point roughly the same
way. The most used operation in ray tracing.
→ [Chapter 2](build-your-own/02-camera.md#vectors)

### Epsilon

A tiny distance used to make up for rounding errors. Rays that start on a
surface are moved this far off it so they don't hit the surface they're
leaving. The full program's is `kSurfaceEpsilon`.
→ [Chapter 7](build-your-own/07-shadows.md#shadow-acne-and-the-epsilon)

### Field of view

How wide an angle the camera sees, usually measured vertically. A wide field
of view is like a wide-angle lens; a narrow one is like a telephoto lens.
→ [Chapter 2](build-your-own/02-camera.md#pointing-the-camera)

### Fresnel effect

Surfaces reflect more light at grazing angles than head-on, which is why a
lake reflects the far shore but you can see into the water at your feet.
Fresnel's equations give the exact amount; Schlick's formula is a common
approximation. → [Chapter 14](build-your-own/14-glass.md#how-much-is-reflected)

### Gamma

The exponent of the curve a screen applies to the values it shows: a value
`v` gives out about `v^2.2` of the screen's full light. Lighting is computed
in amounts of light, which are raised to the power `1/2.2` before saving
(*gamma encoding*), so the screen shows the light that was computed.
→ [Chapter 12](build-your-own/12-gamma.md)

### Hit

Where a ray meets a surface: the [ray parameter](#ray-parameter-t) `t`, the
point, the [normal](#normal) there, and the surface's [material](#material).
→ [Chapter 6](build-your-own/06-scene.md#one-question-for-every-shape)

### Jaggies

Stair-stepped edges, the most visible kind of [aliasing](#aliasing).

### Lambert's cosine law

The light falling on a surface is proportional to the cosine of the angle
between its [normal](#normal) and the direction to the light, `N·L`.
→ [Chapter 4](build-your-own/04-diffuse.md#lamberts-cosine-law)

### Linear interpolation

Mixing two values in a given proportion: `a·(1 − s) + b·s`, which is `a` at
`s = 0` and `b` at `s = 1`. Often shortened to "lerp".

### Local frame

A coordinate system attached to a shape, in which the shape is in a simple
standard position (say, a cylinder along the z-axis). Rays are moved into it,
solved there, and the answer moved back.
→ [Chapter 11](build-your-own/11-frames.md),
[How it works §4](how-it-works.md#working-in-the-shapes-own-frame)

### Material

What a surface is made of, as far as lighting is concerned: its color and
how strong its ambient, diffuse, specular and mirror reflections are.
→ [Chapter 5](build-your-own/05-phong.md#materials)

### Monte Carlo sampling

Estimating something that is hard to compute exactly, such as how much of a
large light a point can see, by averaging random samples. The answer is
noisy, and the noise shrinks with the square root of the number of samples.
→ [Chapter 13](build-your-own/13-soft-shadows.md#counting-rays)

### NaN

"Not a number", the floating-point result of operations such as `0 / 0` or
`sqrt(−1)`. Any arithmetic with NaN gives NaN, so one bad value can spread
across a picture. → [Debugging](debugging.md#the-image-is-all-black)

### Normal

A unit vector perpendicular to a surface at a point, pointing out of it.
Lighting depends on it more than on anything else.
→ [Chapter 4](build-your-own/04-diffuse.md#where-did-we-hit-and-which-way-does-it-face)

### Normalize

Scale a vector to length 1 by dividing it by its length, keeping its
direction. The result is a *unit vector*.

### Path tracing

A ray-tracing method that follows light bouncing randomly between all
surfaces, averaging many samples per pixel. It produces soft shadows, light
bleeding from one surface onto another, and other effects the
[Phong model](#phong-reflection-model) only approximates.
→ [Chapter 15](build-your-own/15-next-steps.md#projects)

### Penumbra

The soft edge of a shadow, where part of a light is hidden. Point lights
can't produce it; lights with a size can. See also [umbra](#umbra).
→ [Chapter 13](build-your-own/13-soft-shadows.md#umbra-and-penumbra)

### Phong reflection model

Lighting as the sum of three terms: [ambient](#ambient-light),
[diffuse](#diffuse-reflection) and [specular](#specular-highlight). Published
by Bui Tuong Phong in 1975.
→ [Chapter 5](build-your-own/05-phong.md)

### Pixel

One dot of an image, with a single color. A ray tracer decides each pixel's
color by tracing one or more rays through it.

### Point light

A light that shines from a single point equally in all directions. Simple to
compute, but its shadows have perfectly sharp edges. Giving the light a
radius softens them ([penumbra](#penumbra)).

### Ray

A half-line with an origin `O` and a direction `D`. Its points are
`O + t·D` for `t ≥ 0`. → [Chapter 2](build-your-own/02-camera.md#rays)

### Ray parameter t

The number that picks a point along a ray, `O + t·D`. Finding where a ray
hits a shape means solving for `t`. Smaller `t` is nearer.

### Recursion

A function calling itself. A ray tracer's `trace` calls itself to find what a
mirror reflects, with a depth limit to stop it.
→ [Chapter 8](build-your-own/08-reflections.md#recursion)

### Refraction

Light bending as it passes from one material into another, such as air into
glass, following [Snell's law](#snells-law).
→ [Chapter 14](build-your-own/14-glass.md)

### Refractive index

How much slower light travels in a material than in a vacuum: 1 for air
(nearly), 1.33 for water, 1.5 for glass, 2.42 for diamond. The bigger the
difference between two materials, the more light bends crossing from one to
the other. → [Chapter 14](build-your-own/14-glass.md#snells-law)

### Shadow acne

Speckles or stripes on surfaces, caused by shadow rays hitting the surface
they start on because of rounding errors. Fixed with an [epsilon](#epsilon).
→ [Debugging](debugging.md#surfaces-are-covered-in-speckles-or-stripes)

### Shadow ray

A ray from a surface point toward a light. If it hits anything on the way,
the point is in shadow for that light.
→ [Chapter 7](build-your-own/07-shadows.md#shadow-rays)

### Shininess

The exponent of the specular term. Higher values make a smaller, sharper
highlight, as on polished surfaces.

### Snell's law

`n1 · sin θ1 = n2 · sin θ2`: how far light bends crossing between materials
with [refractive indices](#refractive-index) `n1` and `n2`, where the angles
are measured from the normal. → [Chapter 14](build-your-own/14-glass.md#snells-law)

### Specular highlight

The bright spot on a shiny surface, where light reflects toward the eye. The
specular term of the [Phong model](#phong-reflection-model).
→ [Chapter 5](build-your-own/05-phong.md#specular)

### Total internal reflection

When light inside glass or water meets the surface at too steep an angle to
get out, [Snell's law](#snells-law) has no answer and all of the light
reflects back inside. It keeps light inside optical fibers.
→ [Chapter 14](build-your-own/14-glass.md#total-internal-reflection)

### Umbra

The part of a shadow where all of the light is hidden, inside the
[penumbra](#penumbra).
→ [Chapter 13](build-your-own/13-soft-shadows.md#umbra-and-penumbra)

### Whitted ray tracing

Ray tracing with recursive reflection and refraction rays and shadow rays,
described by Turner Whitted in 1980. The tutorial and the full program are
both Whitted-style ray tracers.
