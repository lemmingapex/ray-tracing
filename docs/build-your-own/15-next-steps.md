# 15. Where to go next

[Tutorial home](README.md) · Previous: [14. Glass](14-glass.md)

Your ray tracer from chapter 14 and the full program in [src/](../../src/)
work the same way. The full program is organized into files and adds what a
tool needs: a scene file format, more shapes, speed and tests. This chapter
shows where each step lives in the full program, what it does differently,
and why. After that come ideas for taking your own ray tracer further.

## From the steps to the full program

| Step | Tutorial | Full program | What's different |
| --- | --- | --- | --- |
| 1 | `toByte`, `png::write` | [Image.cpp](../../src/image/Image.cpp), [Png.cpp](../../src/image/Png.cpp) | An `Image` class holds colors as doubles until the end. |
| 2 | `Vec3`, `Ray`, `Camera` | [Vec3.h](../../src/math/Vec3.h), [Ray.h](../../src/geometry/Ray.h), [Camera.h](../../src/scene/Camera.h) | Separate `Point3` and `Vec3` names. The camera comes from the scene file, and `rayThrough` normalizes the direction. |
| 3 | `hitSphere` | [Sphere.cpp](../../src/geometry/Sphere.cpp) | The same quadratic. |
| 4–5 | `phong` | `localIllumination` in [Renderer.cpp](../../src/render/Renderer.cpp) | Blinn's half-vector highlight (chapter 5, exercise 3). Ambient and diffuse are colors, and the scene sets one ambient light level. |
| 6 | `Shape`, `Hit`, `closestHit` | [Primitive.h](../../src/geometry/Primitive.h), [Scene.cpp](../../src/scene/Scene.cpp), [Plane.cpp](../../src/geometry/Plane.cpp) | `intersect` returns only `t`. The normal is computed afterwards by `normalAt`, and only for the nearest hit. Rays carry a `tMin` too. |
| 7 | `inShadow`, `kEpsilon` | `localIllumination`, `Scene::anyHit`, `kSurfaceEpsilon` in [Ray.h](../../src/geometry/Ray.h) | Shadow rays have unit directions and stop at the light's distance instead of at `t = 1`. |
| 8 | `trace` with `depth` | `traceRay` in [Renderer.cpp](../../src/render/Renderer.cpp) | The depth limit is a command-line option (`-d`). |
| 9 | the `kSamples` loop | `render` in [Renderer.cpp](../../src/render/Renderer.cpp) | The sample count is an option (`-a`), and rows are shared among threads. |
| 10 | `Triangle` | [Triangle.cpp](../../src/geometry/Triangle.cpp) | The same Möller–Trumbore test. |
| 11 | `turn`, `Frame`, `Box`, `Ellipsoid` | [LocalFrame.h](../../src/geometry/LocalFrame.h), [Box.cpp](../../src/geometry/Box.cpp), [Ellipsoid.cpp](../../src/geometry/Ellipsoid.cpp) | The frame is a 3 × 3 matrix, and can also be made from a single axis for round shapes. |
| 12 | `fromScreen`, `kGamma` | `Image::encodeGamma` in [Image.cpp](../../src/image/Image.cpp) | Gamma is set by the scene file, whose colors are then amounts of light: there is no `fromScreen`. |
| 13 | `lightReaching`, `randomPointInBall` | `lightReaching` in [Renderer.cpp](../../src/render/Renderer.cpp), [Random.h](../../src/math/Random.h) | Shadow rays go to a sunflower pattern of points on a disk facing the point (chapter 13, exercise 3), turned by a random angle for each camera ray. The count is an option (`-s`). |
| 14 | `schlick`, glass in `trace`, `lightThrough` | `fresnel`, `refract` and `transmittance` in [Renderer.cpp](../../src/render/Renderer.cpp) | Fresnel's exact equations (chapter 14, exercise 4). Glass is tinted by its color, and flat shapes act as thin panes. |

And what the full program adds on top:

- **A scene file format.** Scenes are text files, so you can change a scene
  without recompiling. See [SceneParser.cpp](../../src/scene/SceneParser.cpp)
  and [the format](../scene-format.md). Its error messages give the line
  number, which is worth copying.
- **More shapes:** disks, rectangles, cylinders, cones, capsules and tori,
  each solved in its own frame like chapter 11's box and ellipsoid. The torus
  needs a fourth-degree equation
  ([Polynomial.cpp](../../src/math/Polynomial.cpp)).
  [How it works](../how-it-works.md#4-hitting-things) explains each one.
- **A bounding volume hierarchy** ([BVH.cpp](../../src/accel/BVH.cpp)). It
  puts the shapes in a tree of boxes, so a ray only tests the shapes near
  its path. Your `closestHit` loop tests all of them. This is why every shape
  in the full program can report its `bounds()`.
- **Threads.** Each pixel is independent of every other, so the picture is
  split across all CPU cores.
- **Render modes** (`-m flat`, `local`, `normals`, `depth`) that switch off
  parts of `traceRay`, to see each stage on its own. They are very good for
  debugging; see [the debugging guide](../debugging.md#use-the-render-modes).
- **Tests** ([tests/](../../tests/)). One test moves, turns and scales whole
  scenes and checks that the picture stays the same, which catches a lot of
  subtle math mistakes.

A good way to read the full program now is
[How the ray tracer works](../how-it-works.md), which follows the same path
with links into the code.

## Projects

Ordered roughly from a weekend to a month. Each one teaches something new.

**Polish what you have**

- **Tone mapping.** Chapter 12, exercise 3: instead of clamping, compress
  bright values smoothly, so highlights keep their shape.
- **Textures.** Color a surface from an image or a formula, looked up by
  where the ray hit. The checkerboard floor (chapter 6, exercise 1) is the
  first step. For a sphere, convert the hit point to latitude and longitude.
- **A look-at camera with depth of field.** Start rays from random points on
  a small disk (the lens) instead of a single eye point, all aimed through
  the same point on a focus plane. Things at the focus distance stay sharp;
  everything else blurs.
- **Rough mirrors** (chapter 8, exercise 4), using what chapter 13 taught
  about random samples and noise.

**New kinds of objects**

- **Colored glass and nested materials** (chapter 14, exercises 3 and 5):
  glass that darkens with thickness, and a ray that knows which materials
  it's inside, for ice in water or a bubble in glass.
- **Triangle meshes from OBJ files**, with smooth shading (chapter 10,
  exercises 4 and 5). You'll want a BVH quickly.
- **Constructive solid geometry (CSG):** shapes made by adding, subtracting
  and intersecting other shapes, like a sphere with a cylinder drilled out.
  It needs every intersection along the ray, not just the nearest.

**Speed**

- **A BVH** for your own ray tracer. Put each shape in a bounding box, build
  a binary tree by splitting the shapes along the box's longest axis, and
  skip any subtree whose box the ray misses. The full program's
  [BVH.cpp](../../src/accel/BVH.cpp) is about 170 lines.
- **Threads.** Give each thread a share of the rows. `std::thread` and an
  atomic counter of the next row to render are all you need.

**A different kind of renderer**

- **Path tracing.** Instead of Phong's ambient shortcut, bounce rays randomly
  off every surface and let light gather naturally: soft shadows, color
  bleeding from one surface to another, bright caustics under glass, and
  lights that are just glowing objects all come out on their own. Each pixel needs hundreds of samples,
  and the result is physically meaningful. *Ray Tracing in One Weekend*
  (see [further reading](../further-reading.md)) teaches exactly this, and
  you'll recognize most of the first half.

## Keep exploring

- [Further reading](../further-reading.md): books, free online material and the
  original papers.
- [Glossary](../glossary.md): the terms of the trade.
- [input/gallery/](../../input/gallery/): scenes for the full program. Open
  one, change a number, render it again.
