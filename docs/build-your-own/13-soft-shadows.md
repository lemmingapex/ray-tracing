# 13. Soft shadows

[Tutorial home](README.md) · Previous: [12. Gamma](12-gamma.md) · Next: [14. Glass](14-glass.md)

Look at the shadow of your hand under a desk lamp. Close to the desk the
edge is sharp; lift your hand and it blurs. Real lights have a size, and the
shadows of chapter 7 assume they don't. This chapter gives the main light a
radius and sends several shadow rays to it instead of one.

![The scene with the shadows of the balls and the pyramid now soft at the edges, sharpest where each ball touches the floor](images/step13.png)

Program: [steps/13_soft_shadows.cpp](../../steps/13_soft_shadows.cpp) ·
Compare: `diff -u steps/12_gamma.cpp steps/13_soft_shadows.cpp`

## Umbra and penumbra

A point on the floor behind a ball can see all of a big light, some of it,
or none of it:

```
                 ═══════            a light with a size

                    ●               a ball

  ───────────▒▒▒▒▒██████▒▒▒▒▒───────────  the floor
               ↑     ↑     ↑
          penumbra umbra penumbra
```

Where it sees none of the light it is in the **umbra**, the full shadow.
Where it sees part of the light it is in the **penumbra**, and gets that part
of the light. A point light has no penumbra, which is why chapter 7's shadow
edges are perfectly sharp.

The penumbra gets wider as the shadow falls further from the thing that
casts it. Where a ball touches the floor there is no room for one, so the
shadow is sharp there however big the light is.

## Counting rays

How much of the light does a point see? Pick some points on the light at
random, send a shadow ray to each, and count how many get through. That
fraction is an estimate of the part of the light that reaches the point:

```cpp
double lightReaching(const Scene& scene, Point point, const Light& light) {
    if (light.radius == 0) return inShadow(scene, point, light.position) ? 0 : 1;
    int through = 0;
    for (int i = 0; i < kShadowRays; ++i)
        if (!inShadow(scene, point, randomPointInBall(light.position, light.radius))) ++through;
    return double(through) / kShadowRays;
}
```

`inShadow` now takes the point on the light to aim at, instead of the light
itself. `shade` multiplies each light's diffuse and specular terms by the
fraction:

```cpp
double reaching = lightReaching(scene, lifted, light);
if (reaching == 0) continue;  // something blocks all of the light
```

This is the first time the ray tracer uses random numbers to estimate
something it can't compute exactly. Doing that is called **Monte Carlo**
sampling, after the casino, and most modern renderers are built on it.

## A random point in a ball

The lights here are balls of light, so they look the same from every
direction. The simplest way to pick a random point inside a ball is to pick
random points in the cube around it until one lands inside:

```cpp
Point randomPointInBall(Point center, double radius) {
    while (true) {
        Vec3 p{randomBetween(-1, 1), randomBetween(-1, 1), randomBetween(-1, 1)};
        if (dot(p, p) <= 1) return center + p * radius;
    }
}
```

About half of the tries land inside (the ball fills π/6 ≈ 52% of the cube),
so this takes two tries on average. It's called **rejection sampling**.

The random numbers come from `std::mt19937` with a fixed seed, so every run
produces the same picture. That makes changes easy to compare, and a picture
that changes from run to run is hard to debug.

## Noise

Sixteen rays can only give 17 answers (0/16 to 16/16), and two neighboring
points pick different random points on the light, so the penumbra is a little
grainy. Here is the green ball's shadow before (left) and after (right),
enlarged three times:

![Close-up of the green ball's shadow: on the left the edge is sharp; on the right it fades gradually, with a faint grain](images/soft_shadow_zoom.png)

The nine anti-aliasing rays per pixel each get their own sixteen shadow rays,
which averages out most of the grain. More shadow rays mean less noise and
more time: the error of a random estimate shrinks only with the square root
of the number of samples, so halving the noise takes four times the rays.

Only the main light has a radius here (8 units, at a distance of about 54).
The fill light stays a point, and needs just one shadow ray.

## In the full program

The full program spreads its shadow rays more evenly than random points do,
in the sunflower pattern of exercise 3, over a disk facing the point, and
turns the pattern by a random angle for each ray from the camera. Each light
in the scene file can have a radius after its intensity
([the format](../scene-format.md#light)), and `-s` sets the number of shadow
rays. [How it works](../how-it-works.md#soft-shadows) explains the details,
and [19_soft_shadows.txt](../../input/tutorial/19_soft_shadows.txt) shows
the effect.

## Exercises

1. Set `kShadowRays` to 1, 4 and 64. Time each run, and look closely at the
   shadow edges.
2. Set the main light's radius to 2, then 20. What happens to the shadows,
   and where do they stay sharp?
3. **Better than random.** Random points clump together and leave gaps. Spread
   them evenly instead, on a disk facing the point: the `i`th of `n` points
   is at distance `radius · √((i + 0.5) / n)` from the center, at an angle of
   `i · 137.5°`. This is the pattern of seeds in a sunflower. Compare the noise
   with exercise 1 at the same number of rays.
4. **Skip the easy cases.** Most points are fully lit or fully in shadow, and
   16 rays tell you nothing that 4 wouldn't. Send 4 rays first, and only send
   the rest if they disagree. How much faster is it? What could go wrong?

<details>
<summary>Hint for 1</summary>

One ray gives hard shadows again, but with the edge in a random place for
each anti-aliasing ray: a speckled edge. Four rays are visibly grainy, and 64
are smooth but take more than three times as long as 16. Even 16 rays
make this step about four times slower than chapter 12: shadow rays are now
most of the work.
</details>

<details>
<summary>Hint for 2</summary>

A bigger light makes wider penumbras, and at 20 the shadows nearly fade
away. Where a ball touches the floor, the shadow stays sharp at any size,
because nothing is far enough from the ball for its penumbra to spread.
</details>

<details>
<summary>Hint for 3</summary>

Build two unit vectors `u` and `v` at right angles to the direction to the
light (cross products with any vector that isn't parallel to it), then the
point is `center + u·(r cos θ) + v·(r sin θ)`. Without randomness, every
anti-aliasing ray uses the same points, which shows as faint stepped bands;
turn the whole pattern by a random angle each time. 137.5° is the "golden
angle", 360° divided by the golden ratio squared.
</details>

<details>
<summary>Hint for 4</summary>

In this scene it is more than twice as fast. The risk is a thin object that
the four rays happen to miss: then the point is called fully lit even though
it is in partial shadow. Spreading the first four rays out (one in each
quarter of the light) makes that less likely.
</details>
