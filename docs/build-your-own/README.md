# Build your own ray tracer

This tutorial builds a ray tracer from an empty file in fourteen steps. Each
step is a complete program of a few hundred lines that you can compile, run
and change. Each one adds a single idea to the one before. After ten steps
you have a complete ray tracer of about 400 lines; four more add shapes
turned to any angle, gamma, soft shadows and glass. By the end you have this
picture, made by about 600 lines of C++ you understand line by line:

![Spheres, a mirror ball, a glass ball, a gold pyramid, a turned crate and an egg on a polished floor, with soft shadows and reflections](images/step14.png)

The main program in this repository (in [src/](../../src/)) is the same ray
tracer grown up: more shapes, a scene file format, a speed-up structure and
threads. The last chapter maps each step onto it.

## What you need

- A C++17 compiler (GCC, Clang or MSVC). No libraries: each step saves its
  picture with [steps/png.h](../../steps/png.h), a short PNG writer you can
  use without reading it.
- High-school algebra and some trigonometry. Vectors are explained in
  chapter 2 as they come up.
- Enough C++ to read structs, functions and a `for` loop. Chapter 6 uses a
  virtual function.

## How to follow along

The step programs are in [steps/](../../steps/). Read a chapter, then build
and run its step:

```sh
c++ -std=c++17 -O2 -o step03 steps/03_sphere.cpp
./step03                  # writes step03.png
```

Or build them all with the rest of the project:

```sh
cmake --preset release && cmake --build --preset release
build/step03              # writes step03.png in the current folder
```

The best way to learn is to type each step yourself, starting from the
previous one, and to look at the provided program only when you are stuck.
To see exactly what a step adds, compare it with the one before:

```sh
diff -u steps/05_phong.cpp steps/06_scene.cpp
```

Every chapter ends with exercises. Hints and answers are folded away under
"Hint"; try the exercise first.

If your picture looks wrong, [the debugging guide](../debugging.md) shows the
usual mistakes and what they look like. [The glossary](../glossary.md)
explains the terms.

## The chapters

| # | Chapter | You learn | Step |
| --- | --- | --- | --- |
| 1 | [Make a picture](01-image.md) | Pixels, colors, writing an image file | [01_image.cpp](../../steps/01_image.cpp) |
| 2 | [A camera that shoots rays](02-camera.md) | Vectors, rays, turning a pixel into a ray | [02_camera.cpp](../../steps/02_camera.cpp) |
| 3 | [Hit a sphere](03-sphere.md) | Ray–sphere intersection with the quadratic formula | [03_sphere.cpp](../../steps/03_sphere.cpp) |
| 4 | [Diffuse light](04-diffuse.md) | Surface normals and Lambert's cosine law | [04_diffuse.cpp](../../steps/04_diffuse.cpp) |
| 5 | [The Phong lighting model](05-phong.md) | Ambient, diffuse and specular light; materials | [05_phong.cpp](../../steps/05_phong.cpp) |
| 6 | [A scene of many shapes](06-scene.md) | Shapes as classes, planes, the nearest hit, several lights | [06_scene.cpp](../../steps/06_scene.cpp) |
| 7 | [Shadows](07-shadows.md) | Shadow rays and floating-point care | [07_shadows.cpp](../../steps/07_shadows.cpp) |
| 8 | [Reflections](08-reflections.md) | Recursion: rays that spawn rays | [08_reflections.cpp](../../steps/08_reflections.cpp) |
| 9 | [Anti-aliasing](09-antialiasing.md) | Sampling: many rays per pixel | [09_antialiasing.cpp](../../steps/09_antialiasing.cpp) |
| 10 | [Triangles](10-triangles.md) | The Möller–Trumbore test; building models from triangles | [10_triangles.cpp](../../steps/10_triangles.cpp) |
| 11 | [Shapes in their own frames](11-frames.md) | Turning vectors, frames, boxes and ellipsoids | [11_frames.cpp](../../steps/11_frames.cpp) |
| 12 | [Gamma](12-gamma.md) | Amounts of light versus screen values | [12_gamma.cpp](../../steps/12_gamma.cpp) |
| 13 | [Soft shadows](13-soft-shadows.md) | Lights with a size; random sampling and noise | [13_soft_shadows.cpp](../../steps/13_soft_shadows.cpp) |
| 14 | [Glass](14-glass.md) | Snell's law, total internal reflection and Fresnel | [14_glass.cpp](../../steps/14_glass.cpp) |
| 15 | [Where to go next](15-next-steps.md) | How the full program in `src/` extends each step, and projects to try | |

Chapters 1 to 10 make a complete ray tracer. Chapters 11 to 14 each add one
feature to it. Their ideas hardly depend on each other, so you can read them
in any order, though each program starts from the one before.

![The fourteen steps, from a color gradient to the finished scene](images/steps.png)

## Afterwards

- [How the ray tracer works](../how-it-works.md) explains the full program's
  algorithm, including the shapes this tutorial leaves out (disks,
  rectangles, cylinders, cones, capsules and tori) and the BVH that makes big
  scenes fast.
- [input/tutorial/](../../input/tutorial/) has scenes for the full program
  that show each idea on its own; try them with the render modes (`-m`).
- [Further reading](../further-reading.md) lists books, free online material and the
  original papers.
