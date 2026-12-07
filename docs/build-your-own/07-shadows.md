# 7. Shadows

[Tutorial home](README.md) · Previous: [6. A scene of many shapes](06-scene.md) · Next: [8. Reflections](08-reflections.md)

A point is in shadow when something blocks the straight line between it and
the light. A ray tracer can test exactly that: send a ray from the point
toward the light and see whether it hits anything on the way. This is where
ray tracing starts to beat simpler ways of drawing 3D: shadows come out right
with a few lines of code.

![The three balls now cast shadows on the floor: a dark one toward the lower right from the main light, and a faint, long one to the left from the fill light](images/step07.png)

Program: [steps/07_shadows.cpp](../../steps/07_shadows.cpp) ·
Compare: `diff -u steps/06_scene.cpp steps/07_shadows.cpp`

## Shadow rays

For each light, before adding its diffuse and specular light, `shade` asks:

```cpp
bool inShadow(const Scene& scene, Point point, const Light& light) {
    Ray toLight{point, light.position - point};
    for (const auto& shape : scene.shapes)
        if (shape->intersect(toLight, 1)) return true;
    return false;
}
```

Two things make this short:

- **The light is at `t = 1`.** The ray's direction is the whole way from the
  point to the light, not a unit vector. So `t = 1` is the light itself, and
  only hits with `t < 1` are between the point and the light. Passing
  `tMax = 1` is exactly the right limit. An object *beyond* the light can't
  cast a shadow toward it.
- **Any hit will do.** We don't need the nearest blocker, only whether there
  is one, so the loop stops at the first.

If the point is in shadow, that light adds nothing. The ambient term and the
other lights still count, which is why the shadows aren't black and why each
ball has two shadows: a dark one cast against the main light, and a fainter
one cast against the dim fill light.

```cpp
for (const Light& light : scene.lights) {
    Vec3 toLight = normalize(light.position - hit.point);
    double diffuse = dot(hit.normal, toLight);
    if (diffuse <= 0) continue;                    // the light is behind the surface
    if (inShadow(scene, lifted, light)) continue;  // something blocks the light
    ...
}
```

## Shadow acne, and the epsilon

What is `lifted`? Try starting the shadow ray at `hit.point` and you get this:

![Left: every surface is covered in dark speckles and stripes. Right: the same scene, clean](../images/bug_acne.png)

This is **shadow acne**. Computers store numbers with limited precision, so
the computed hit point is almost never exactly on the surface. About half the
time it lands a tiny bit *below* it. A shadow ray starting there hits the very
surface it's leaving, at a tiny `t`, and the point decides it is in its own
shadow. Which points land below is close to random, hence the speckles.

The fix is to start the shadow ray a tiny distance off the surface, along the
normal (which `trace` already turned to face the viewer, and so toward the
lit side):

```cpp
// How far to lift a new ray off the surface it starts on. Rounding errors
// put a computed hit point a hair above or below the true surface; a ray
// starting below it would hit the surface it is leaving.
const double kEpsilon = 1e-6;
...
Point lifted = hit.point + hit.normal * kEpsilon;
```

The size of epsilon is a compromise. Too small and the acne comes back; too
large and shadows detach from the objects that cast them, because contact
points get skipped. A millionth of a unit works for scenes a few units across.
Scenes much larger or smaller need it scaled to match.

This problem is not unique to shadows: any ray that starts on a surface needs
the same care, including the reflected rays of the next chapter.

## Hard shadows

The shadow edges are perfectly sharp, because the light is a single point:
each point either sees it or doesn't. Real lights have a size, and points
that can see part of the light are in **penumbra**, a soft edge. Exercise 3
fakes that, and [chapter 13](13-soft-shadows.md) does it with random
samples.

## Exercises

1. Remove the `tMax` limit from `inShadow` (pass `kInfinity`), and put a
   sphere *behind* the light. What goes wrong?
2. Set `kEpsilon` to `0`, then to `0.1`. Look closely where each ball touches
   the floor.
3. **Soft shadows.** Replace each point light with a small square of 16
   point lights, each with 1/16 of the intensity. What happens to the shadow
   edges, and to the running time?
4. Make shadows colored: a ball that lets some light through (say, red glass)
   casts a reddish shadow. What would `inShadow` need to return? (Chapter 14
   adds glass, with shadows that let light through.)

<details>
<summary>Hint for 1</summary>

The sphere behind the light now "blocks" it, and points on the floor whose
shadow rays point at it go dark even though nothing is between them and the
light. With the lights far away in this scene you have to place the sphere
past them, around `(-25, 50, 37)`.
</details>

<details>
<summary>Hint for 2</summary>

At 0 you get acne. At 0.1 every shadow ray from the floor starts 0.1 units
up, which is enough to slip past the lowest, narrowest part of a ball. A
bright gap opens between each ball and its shadow, and the balls start to
look as if they float.
</details>

<details>
<summary>Hint for 3</summary>

Points near the shadow's edge see some of the 16 lights and not others, so
they get a partial shadow. Shadow rays now cost 16 times as much. Spreading
the lights randomly (instead of on a grid) turns visible banding into noise,
which the eye finds less objectionable.
</details>

<details>
<summary>Hint for 4</summary>

Return a `Color`, the fraction of light that gets through (1 for clear, 0 for
blocked), and multiply the light's contribution by it. Shapes would need a
"transmission" color in their material.
</details>
