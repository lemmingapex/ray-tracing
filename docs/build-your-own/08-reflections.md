# 8. Reflections

[Tutorial home](README.md) · Previous: [7. Shadows](07-shadows.md) · Next: [9. Anti-aliasing](09-antialiasing.md)

What does a mirror look like? Like whatever it reflects. To color a point on
a mirror, the ray tracer bounces the ray off it and asks what the bounced ray
sees, which is exactly the question `trace` already answers. So `trace` calls
itself. This idea, from Turner Whitted's 1980 paper, is what turned ray
tracing from a curiosity into a rendering method.

![A mirror ball now stands behind the red ball, reflecting the sky, the balls and the floor; the floor itself reflects the balls faintly](images/step08.png)

Program: [steps/08_reflections.cpp](../../steps/08_reflections.cpp) ·
Compare: `diff -u steps/07_shadows.cpp steps/08_reflections.cpp`

## Bouncing a ray

A mirror reflects an incoming ray the way a ball bounces off a wall: the
angle out equals the angle in. That's the `reflect` function from chapter 5,
applied to the ray's direction:

```
   incoming      N      reflected
          \      |      /
           \     |     /
            \    |    /
             ↘   |   ↗
   ───────────── ● ─────────────
```

The bounced ray starts at the hit point, lifted off the surface by
`kEpsilon` for the same reason shadow rays are (chapter 7), and heads off in
the reflected direction:

```cpp
Ray bounce{hit->point + hit->normal * kEpsilon, reflect(ray.direction, hit->normal)};
```

## Recursion

The material gets one more number, `reflectivity`: 0 for no mirror at all, 1
for a perfect mirror. A surface's color mixes its own shaded color with what
the bounced ray sees, in that proportion:

```cpp
Color trace(const Scene& scene, const Ray& ray, int depth) {
    std::optional<Hit> hit = closestHit(scene, ray);
    if (!hit) return background(ray);
    if (dot(hit->normal, ray.direction) > 0) hit->normal = -hit->normal;
    Color color = shade(scene, *hit, -normalize(ray.direction));

    // A mirror mixes in what the bounced ray sees.
    double reflectivity = hit->material->reflectivity;
    if (reflectivity > 0 && depth < kMaxDepth) {
        Ray bounce{hit->point + hit->normal * kEpsilon, reflect(ray.direction, hit->normal)};
        color = color * (1 - reflectivity) + trace(scene, bounce, depth + 1) * reflectivity;
    }
    return color;
}
```

The bounced ray may hit another mirror and bounce again, and again. In the
picture, the mirror ball reflects the floor, and the floor (reflectivity
0.25) reflects the mirror ball reflecting the floor.

## Stopping

Two mirrors facing each other would bounce a ray back and forth forever, and
the program would crash when the call stack ran out. So `trace` counts the
bounces in `depth`, and stops bouncing once it reaches `kMaxDepth` (5 here).
At the limit, the surface just shows its own shaded color.

Five bounces is plenty for most scenes. Each bounce is mixed in at
`reflectivity` strength, so what the fifth bounce sees contributes at most
`0.9⁵ ≈ 0.6` of the pixel, and usually far less. The full program's
[mirrors tutorial scene](../../input/tutorial/06_mirrors.txt) shows two facing
mirrors at different limits:

![Objects between two facing mirrors, with a limit of 1, 3 and 20 bounces](../images/mirrors.png)

## The mirror ball's material

```cpp
// color, ambient, diffuse, specular, shininess, reflectivity
const Material mirror{{0.9, 0.9, 0.9}, 0.05, 0.1, 0.9, 200, 0.9};
```

A mirror has almost no color of its own: little ambient and diffuse, a sharp
highlight, and reflectivity 0.9. A perfect mirror (reflectivity 1) is possible
but looks odd, because real mirrors always absorb a little light.

## Exercises

1. Set `kMaxDepth` to 0, 1 and 2, and compare the mirror ball each time.
2. Put two big mirrors facing each other, with a ball between them. Count the
   reflections you can see. Does it match `kMaxDepth`?
3. Real surfaces reflect more at grazing angles. Look at a table top from low
   down and it becomes mirror-like. This is the **Fresnel effect**. Schlick's
   approximation is `R = R₀ + (1 − R₀)(1 − cos θ)⁵`, where `cos θ = N·V`
   and `R₀` is the reflectivity seen head-on. Use it for the floor, with
   `R₀ = 0.04`.
4. **Fuzzy reflections.** Add a small random offset to the bounced direction,
   and trace several bounced rays per hit, averaging them. The mirror ball
   becomes brushed metal. What happens to the running time?
5. **Refraction.** Glass bends light as it enters and leaves. Look up
   Snell's law, and add a `transparency` and a `refractiveIndex` to the
   material. You'll need to know whether the ray is entering or leaving the
   shape; the dot product of the ray and the outward normal, before any
   flipping, tells you. [Chapter 14](14-glass.md) builds this step by step;
   try it on your own first.

<details>
<summary>Hint for 1</summary>

At 0 the mirror ball is a dull gray ball with a highlight. At 1 it reflects
the scene, but where it reflects the floor, the floor's own reflection is
missing. At 2 it's hard to see any difference from 5.
</details>

<details>
<summary>Hint for 2</summary>

Each reflection of a reflection costs one bounce, so you can count about
`kMaxDepth` copies of the ball before the reflections stop and the mirror
shows its own flat color.
</details>

<details>
<summary>Hint for 3</summary>

Replace `reflectivity` with `R` computed per hit. You need `toEye`, which
`trace` already computes for `shade`. With `R₀ = 0.04` the floor reflects
little where it is close to the camera and a lot near the horizon.
</details>

<details>
<summary>Hint for 4</summary>

One way to get a random offset is a random point inside a small sphere, like
`roughness * (random vector in the unit sphere)`. The cost is the number of
bounced rays per hit, raised to the power of the number of bounces: 8 rays
and 3 bounces is 512 rays. Limit fuzzy bounces to depth 0, or trace just one
random ray per hit and rely on anti-aliasing (next chapter) to average them.
</details>
