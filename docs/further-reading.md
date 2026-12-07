# Further reading

Where to go after the [tutorial](build-your-own/README.md) and
[how it works](how-it-works.md). Each entry says what it is good for.

## Start here

- **Peter Shirley, Trevor David Black and Steve Hollasch, *Ray Tracing in One
  Weekend* and its sequels** ([raytracing.github.io](https://raytracing.github.io/)).
  Free. The best next step: it builds a ray tracer much like this one, then
  turns it into a path tracer with soft shadows, blurry reflections, glass and
  depth of field. *The Next Week* adds textures, motion blur and a BVH; *The
  Rest of Your Life* covers the Monte Carlo math behind it all.
- **Gabriel Gambetta, *Computer Graphics from Scratch***
  ([gabrielgambetta.com](https://gabrielgambetta.com/computer-graphics-from-scratch/)).
  Free online. Half the book is a ray tracer in the same spirit as this
  tutorial; the other half builds a rasterizer, the method GPUs and games use,
  from the same starting point. Reading both halves shows what each method is
  good at.
- **Scratchapixel** ([scratchapixel.com](https://www.scratchapixel.com/)).
  Free lessons on nearly every topic here, from geometry and the camera to
  ray–shape intersections and light transport, with the math derived step by
  step.

## Books

- **Matt Pharr, Wenzel Jakob and Greg Humphreys, *Physically Based Rendering:
  From Theory to Implementation*** ([pbr-book.org](https://pbr-book.org/)).
  Free online. The definitive reference for how production renderers work,
  written as a complete, documented renderer. Dense, but everything is
  there: cameras, sampling, materials, lights and acceleration structures.
- **Steve Marschner and Peter Shirley, *Fundamentals of Computer Graphics*.**
  A standard university textbook. The ray tracing chapter is short and clear,
  and the chapters on linear algebra, transformations and shading fill in
  the math this repository uses.
- **Tomas Akenine-Möller, Eric Haines, Naty Hoffman and others, *Real-Time
  Rendering*** ([realtimerendering.com](https://www.realtimerendering.com/)).
  How games and other interactive programs draw images fast. Useful for
  seeing how the same lighting ideas are approximated when every frame has
  16 milliseconds.
- **Eric Haines and Tomas Akenine-Möller (editors), *Ray Tracing Gems*, and
  Adam Marrs, Peter Shirley and Ingo Wald (editors), *Ray Tracing Gems II*.**
  Free PDFs (linked from realtimerendering.com). Short, practical articles from
  people who build ray tracers for a living. Good for specific problems, like
  avoiding self-intersection more robustly than a fixed epsilon.

## Small programs worth reading

- **Kevin Beason, smallpt** ([kevinbeason.com/smallpt](https://www.kevinbeason.com/smallpt/)).
  A complete path tracer in 99 lines of C++. Very dense, but once you've
  finished the tutorial you can work out every line, and it shows how little
  code physically based rendering needs.

## Papers

The ideas in this repository, in the order they were published. Most are
short and readable once you've built the tutorial.

- **Arthur Appel, "Some Techniques for Shading Machine Renderings of Solids",
  1968.** The first description of casting rays from the eye to find what is
  visible, and of rays toward the light to find shadows.
- **Bui Tuong Phong, "Illumination for Computer Generated Pictures", 1975.**
  The ambient + diffuse + specular lighting model of
  [chapter 5](build-your-own/05-phong.md), and interpolating normals across
  polygons for smooth shading.
- **James F. Blinn, "Models of Light Reflection for Computer Synthesized
  Pictures", 1977.** Among other things, the half-vector highlight that the
  full program uses.
- **Turner Whitted, "An Improved Illumination Model for Shaded Display",
  1980.** Recursive rays for reflection and refraction: the paper that made
  ray tracing what it is ([chapters 8](build-your-own/08-reflections.md) and
  [14](build-your-own/14-glass.md)).
- **Robert L. Cook, Thomas Porter and Loren Carpenter, "Distributed Ray
  Tracing", 1984.** Many rays per pixel, spread over area, time and lens
  position, give soft shadows, motion blur, depth of field and blurry
  reflections in one framework. Its soft shadows are those of
  [chapter 13](build-your-own/13-soft-shadows.md).
- **James T. Kajiya, "The Rendering Equation", 1986.** One equation that
  describes all light transport, and path tracing as a way to solve it. The
  foundation of modern film rendering.
- **Timothy L. Kay and James T. Kajiya, "Ray Tracing Complex Scenes", 1986.**
  Bounding volumes built from slabs, the ancestor of the box test and the BVH
  in the full program.
- **Christophe Schlick, "An Inexpensive BRDF Model for Physically-based
  Rendering", 1994.** Includes the widely used approximation of the Fresnel
  effect ([chapter 8, exercise 3](build-your-own/08-reflections.md#exercises),
  and [chapter 14](build-your-own/14-glass.md#how-much-is-reflected)).
- **Tomas Möller and Ben Trumbore, "Fast, Minimum Storage Ray/Triangle
  Intersection", 1997.** The triangle test of
  [chapter 10](build-your-own/10-triangles.md) and the full program.
- **Eric Veach, *Robust Monte Carlo Methods for Light Transport Simulation*,
  PhD thesis, 1997.** Multiple importance sampling and bidirectional path
  tracing. Where to go once path tracing makes sense and you want it to be
  fast and noise-free.
