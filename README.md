# Educational Ray Tracing

A small, readable ray tracer in modern C++, written to show how computers
turn a description of a 3D scene into a picture. It is built up in small
steps, each one a classic idea in computer graphics.

![Sixteen scenes from input/gallery: a snowman, a chessboard, a linked chain, Newton's cradle, a rainbow, a temple, glass marbles on a checkerboard, a gyroscope, the Utah teapot, a castle with a moat and a drawbridge, a trefoil knot, penguins, a kaleidoscope, a low-poly island, a pool table and a wave of spheres](docs/images/gallery.png)

- **About 3,300 lines of commented C++17, with no dependencies.** It needs only a compiler and CMake.
- **Shapes:** spheres, triangles, planes, disks, rectangles, ellipsoids and boxes turned to any angle, tori, cylinders, cones and capsules.
- **Lighting:** Phong lighting, hard and soft shadows, mirror reflections, glass that bends light, and multiple lights.
- **Image quality:** anti-aliasing, gamma correction, and PNG output from a small built-in encoder.
- **Speed:** a bounding volume hierarchy (BVH) and multithreading.
- **Render modes:** you can turn off features to see each stage of the algorithm on its own.
- **Tests:** unit tests for the math, every shape, the parser, the image writers and the renderer.
- **A tutorial:** [build your own ray tracer](docs/build-your-own/README.md) from an empty file, in fourteen small programs.

## Quick start

You need CMake 3.21 or newer and a C++17 compiler.

```sh
cmake --preset release                 # configure into build/
cmake --build --preset release         # compile build/raytrace
build/raytrace input/gallery/reflections.txt -a 3 -o reflections.png
open reflections.png                   # macOS; use xdg-open on Linux
```

[input/](input/) has more than 40 scenes to try. Each one starts with a
comment that says what it shows. `input/tutorial/` builds up the ideas one at
a time: first how a picture is made (lighting, shadows, mirrors, cameras)
using only spheres and planes, then the other shapes from easiest to
hardest, and last gamma, soft shadows and glass. `input/gallery/` has bigger scenes that combine them. To
render every scene to `build/renders/`, run
`cmake --build build --target renders`.

Editors such as VS Code, CLion and Visual Studio read
[CMakePresets.json](CMakePresets.json) and offer the same builds from their UI.

## Using it

```
raytrace [options] [scene.txt]
```

Without a scene file, it reads `input.txt` and writes `output.png`.
Otherwise the image is written next to the scene as a `.png`, unless you
pass `-o`.

| Option | Meaning |
| --- | --- |
| `-o FILE` | Output PNG file (`.png` is added if missing) |
| `-r WxH` | Override the resolution, e.g. `-r 256x256` for a quick preview |
| `-a N` | Anti-aliasing: trace N×N rays per pixel and average them |
| `-d N` | Maximum number of bounces off mirrors and through glass (default 5) |
| `-s N` | Shadow rays per light with a radius, for soft shadows (default 16) |
| `-m MODE` | `flat`, `local`, `full` (default), `normals` or `depth` (see below) |
| `-j N` | Number of threads (default: all cores) |
| `-q` | Quiet |

Scenes are plain text files. [docs/scene-format.md](docs/scene-format.md)
describes the format, and [input/](input/) has many examples.

## Learning from it

There are two ways in, and they meet in the middle:

- **Build one yourself.** [Build your own ray tracer](docs/build-your-own/README.md)
  is a tutorial in fifteen chapters. Fourteen of them each come with a short,
  complete program in [steps/](steps/): a picture, a camera, a sphere,
  lighting, a scene, shadows, reflections, anti-aliasing, triangles, shapes
  turned to any angle, gamma, soft shadows and glass. Every chapter has
  exercises, and the last one maps each step onto this program.
- **Read this one.** [How it works](docs/how-it-works.md) walks through the
  whole algorithm with the math and links to the code.

Along the way, [debugging](docs/debugging.md) shows the usual mistakes and
what they look like, the [glossary](docs/glossary.md) defines the terms, and
[further reading](docs/further-reading.md) points to books and the original
papers.

![The tutorial's fourteen steps, from a color gradient to spheres, a mirror ball, a pyramid, a turned crate, soft shadows and a glass ball](docs/build-your-own/images/steps.png)

The render modes show the ray tracer one stage at a time:

![input/gallery/shapes.txt rendered in flat, local, full, normals and depth modes](docs/images/render_modes.png)

| `flat` | `local` | `full` | `normals` | `depth` |
| --- | --- | --- | --- | --- |
| What is visible at each pixel? | Phong lighting | Plus shadows (and reflections) | Surface orientation | Distance from the eye |

To read the source, this order follows the same path as
[how it works](docs/how-it-works.md):

1. [Vec3.h](src/math/Vec3.h) and [Ray.h](src/geometry/Ray.h): points, directions and colors, and the ray `P(t) = O + tD`.
2. [Camera.h](src/scene/Camera.h): turning a pixel into a ray.
3. [Sphere.cpp](src/geometry/Sphere.cpp), [Plane.cpp](src/geometry/Plane.cpp) and [Triangle.cpp](src/geometry/Triangle.cpp): finding where a ray hits each shape.
   Then [LocalFrame.h](src/geometry/LocalFrame.h), [Disk.cpp](src/geometry/Disk.cpp), [Rectangle.cpp](src/geometry/Rectangle.cpp), [Box.cpp](src/geometry/Box.cpp), [Ellipsoid.cpp](src/geometry/Ellipsoid.cpp), [Cylinder.cpp](src/geometry/Cylinder.cpp), [Cone.cpp](src/geometry/Cone.cpp), [Capsule.cpp](src/geometry/Capsule.cpp) and [Torus.cpp](src/geometry/Torus.cpp): solving in the shape's own frame, up to the torus's quartic equation in [Polynomial.cpp](src/math/Polynomial.cpp).
4. `traceRay` in [Renderer.cpp](src/render/Renderer.cpp): visibility, lighting, soft shadows, reflection and refraction. This is the heart of the program.
5. `render` in [Renderer.cpp](src/render/Renderer.cpp): the pixel loop, anti-aliasing, threads and gamma.
6. [BVH.cpp](src/accel/BVH.cpp): skipping most of the objects for most of the rays.
7. [SceneParser.cpp](src/scene/SceneParser.cpp), [Image.cpp](src/image/Image.cpp) and [Png.cpp](src/image/Png.cpp): reading scenes and writing images.

## Project layout

```
src/main.cpp    command-line front end
src/math/       Vec3, Mat3, Transform, Polynomial, Random: the math everything else uses
src/geometry/   rays, bounding boxes, materials, and the shapes
src/accel/      the BVH that skips most shapes for most rays
src/scene/      camera, scene, and the scene-file parser
src/image/      the pixel buffer and the PNG writer
src/render/     tracing rays and shading: the heart of the program
tests/          unit tests (tiny built-in framework; run with `ctest --preset release`)
steps/          the build-your-own tutorial's step programs, one file each
input/tutorial/ one idea per scene, in order: lighting, shadows, mirrors, cameras, shapes, gamma, soft shadows, glass
input/gallery/  bigger scenes that combine everything
input/bench/    heavy scenes for timing
docs/           how it works, the tutorial, debugging, glossary, scene format, reading list
tools/          scripts that generate scenes (many spheres, triangle meshes) and the gallery image
```

## Performance

![2,500 colored and mirrored spheres on a reflective floor](docs/images/many_spheres.png)

The benchmark scene above has 2,500 spheres. It is generated by
[tools/generate_spheres.py](tools/generate_spheres.py).

These timings were measured on a 16-core Apple Silicon laptop.

| | 1 thread | All 16 cores |
| --- | --- | --- |
| All 45 `tutorial` and `gallery` scenes, each at its own size (up to 1920×1200) | 69 s | 7.3 s |
| `bench/cube_of_spheres.txt` (400 spheres, 1024×1024) | 0.15 s | 0.015 s |
| 2,500 spheres at 640×360 | 0.07 s | |

The speed comes from three things:

- **Cheap math:** vector math is inlined, and anything that doesn't depend on the ray (like a shape's local frame) is computed once per object rather than once per ray.
- **The BVH:** each ray tests a handful of objects instead of all of them. Testing every ray against all 2,500 spheres makes that scene about 35× slower.
- **Threads:** rows of pixels are rendered in parallel.

To reproduce the single-scene numbers, run `cmake --build build --target bench`.

## Testing

```sh
ctest --preset release      # unit tests, every sample scene, every tutorial step

# The same with AddressSanitizer and UndefinedBehaviorSanitizer, in build-debug/:
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
```

The tests check every shape's math against hand-computed answers, and check
that the BVH and threads never change a single pixel. They also test the
parser's error messages.

One end-to-end test takes every scene in `input/`, then rotates, scales and
moves the camera, lights and objects together, three random ways. Each time it
checks that the image is unchanged. It fails if any code depends on where
things are or which way they face: a camera that assumes it looks down an axis,
an epsilon that breaks far from the origin, or an intersection routine that
gets rotated shapes wrong.

## Ideas for what to build next

Each of these is a self-contained exercise. The tutorial's
[last chapter](docs/build-your-own/15-next-steps.md#projects) has more, with
hints.

- **Textures.** Make a checkerboard floor by choosing the color from the hit point.
- **Triangle meshes.** Load models from `.obj` files. The BVH keeps thousands of triangles fast.
- **Colored glass by depth.** Tint light by how far it travels inside the glass (Beer's law), so thick glass is darker than thin.
- **Rough mirrors.** Blur reflections by jittering the bounced ray, the way soft shadows jitter the shadow ray.
- **A better BVH.** Build it with the surface area heuristic (SAH) instead of median splits.
- **Depth of field.** Use a lens with an aperture instead of a pinhole.
- **Path tracing.** Bounce rays randomly to get global illumination: color bleeding, caustics and soft light.

## License

MIT. See [LICENSE](LICENSE).
