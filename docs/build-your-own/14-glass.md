# 14. Glass

[Tutorial home](README.md) · Previous: [13. Soft shadows](13-soft-shadows.md) · Next: [15. Where to go next](15-next-steps.md)

Glass does two things at once. Some of the light that reaches it is
reflected, like a dim mirror, and the rest goes in, bending as it crosses
the surface. The bending is **refraction**, and it is why a glass ball shows
the world behind it upside down. This chapter adds transparent materials and
puts a glass ball in front of the others.

![A glass ball stands in front of the blue and red balls, showing the pyramid upside down and the two balls swapped left for right](images/step14.png)

Program: [steps/14_glass.cpp](../../steps/14_glass.cpp) ·
Compare: `diff -u steps/13_soft_shadows.cpp steps/14_glass.cpp`

## Snell's law

Light travels more slowly in glass than in air. Each material's
**refractive index** `n` says how much slower: light in glass with `n = 1.5`
moves at 1/1.5 of its speed in a vacuum. Where light crosses from one
material into another, it changes direction according to **Snell's law**:

```
n1 · sin θ1 = n2 · sin θ2
```

`θ1` is the angle between the incoming ray and the normal, and `θ2` the angle
between the bent ray and the normal on the other side:

```
                N
                │      ╱ incoming
                │ θ1 ╱
                │  ╱     n1 = 1   (air)
                │╱
   ─────────────●──────────────
               ╱│        n2 = 1.5 (glass)
              ╱ │
             ╱θ2│
            ╱   │
       bent
```

Going into a slower material, the ray bends toward the normal; coming out, it
bends away. Some indices:

| Material | n |
| --- | --- |
| Air | 1.0003 (1 is close enough) |
| Water | 1.33 |
| Glass | 1.5 |
| Diamond | 2.42 |

## The bent direction

Split the incoming unit direction `D` into a part along the normal and a part
along the surface. Snell's law says the part along the surface is scaled by
`n1/n2`. The part along the normal is then whatever makes the bent direction
a unit vector again. Written with cosines, which are dot products, that's:

```
ratio = n1 / n2
cos θ1 = −D · N
sin² θ2 = ratio² · (1 − cos² θ1)
cos θ2 = √(1 − sin² θ2)

bent = ratio · D + (ratio · cos θ1 − cos θ2) · N
```

`N` here is the normal on the side the ray comes from, which `trace` already
arranges by flipping it.

## Total internal reflection

If `sin² θ2` comes out bigger than 1, there is no angle the light can leave
at. That happens when going from glass into air at a steep angle (more than
41.8° from the normal for `n = 1.5`). All of the light reflects back inside.
This **total internal reflection** is what keeps light inside an optical
fiber, and part of what makes the bright rim on the edge of a glass ball.

## How much is reflected

Look at a window head-on and you see mostly through it; look along it at a
grazing angle and it becomes a mirror. Fresnel's equations give the exact
fraction reflected, but Christophe Schlick's approximation is simpler and
close enough:

```cpp
double schlick(double cosine, double n1, double n2) {
    double r0 = (n1 - n2) / (n1 + n2);
    r0 = r0 * r0;  // the reflectance head on
    return r0 + (1 - r0) * std::pow(1 - cosine, 5);
}
```

Head-on, glass reflects `((1 − 1.5) / (1 + 1.5))² = 4%`. The fraction is the
same for light going in and coming out between the same two angles, so the
approximation uses the larger of the two angles, which has the smaller
cosine: `schlick(std::min(cosI, cosT), n1, n2)`.

## Inside or outside

A ray hitting the glass ball from outside goes from air (1) into glass (1.5).
A ray already inside goes from glass into air, and the two indices swap.
`trace` can tell them apart: the shape's normal points out, so a ray inside
travels the same way as the normal. That is the test it already makes to
flip the normal, now kept in a variable:

```cpp
bool inside = dot(hit->normal, ray.direction) > 0;
if (inside) hit->normal = -hit->normal;
```

## Tracing through

The material gets two new fields, `transparency` (0 for opaque, 1 for clear)
and `refractiveIndex`. After the mirror step, `trace` handles glass:

```cpp
double transparency = hit->material->transparency;
if (transparency > 0 && depth < kMaxDepth) {
    Vec3 d = normalize(ray.direction);
    Vec3 n = hit->normal;
    double n1 = 1, n2 = hit->material->refractiveIndex;  // from air into glass...
    if (inside) std::swap(n1, n2);                       // ...or from glass out into air
    double ratio = n1 / n2;
    double cosI = -dot(d, n);
    double sin2T = ratio * ratio * (1 - cosI * cosI);  // Snell's law, squared

    double reflected = 1;
    Color through;
    if (sin2T <= 1) {
        double cosT = std::sqrt(1 - sin2T);
        reflected = schlick(std::min(cosI, cosT), n1, n2);
        Vec3 bent = d * ratio + n * (ratio * cosI - cosT);
        through = trace(scene, Ray{hit->point - n * kEpsilon, bent}, depth + 1);  // start just past the surface
    }
    Ray bounce{hit->point + n * kEpsilon, reflect(d, n)};
    Color glass = trace(scene, bounce, depth + 1) * reflected + through * (1 - reflected);
    color = color * (1 - transparency) + glass * transparency;
}
```

Two rays leave each glass surface: one reflected and one bent. The bent ray
starts just *below* the surface, so that it doesn't hit the surface it's
crossing. Inside the ball it meets the far side, where the same code runs
again with the indices swapped.

The glass material has no diffuse light, because clear glass doesn't scatter
light, and a strong highlight, because only the 10% that isn't transparent
shows it:

```cpp
const Material glass{fromScreen({1, 1, 1}), 0, 0, 1, 300, 0, 0.9, 1.5};
```

## A ball is a lens

The ball in the picture shows the pyramid upside down, with the blue ball on
the right and the red ball on the left. Rays through the top of the ball
bend down and see the floor; rays through the bottom bend up and see the
sky. A glass ball is a strong lens, and like the lens in a camera or an eye,
it forms an upside-down image.

## Glass shadows

A glass ball should cast a lighter shadow than a red one. `inShadow` becomes
`lightThrough`, which returns how much of the light gets past, instead of
yes or no:

```cpp
double through = 1;
for (const auto& shape : scene.shapes) {
    if (std::optional<Hit> hit = shape->intersect(toTarget, 1)) {
        through *= hit->material->transparency;
        if (through == 0) return 0;  // opaque: no need to look further
    }
}
return through;
```

Real glass does more: it bends the light on the way to the floor and
focuses it into a bright spot, a **caustic**. Shadow rays go in a straight
line to the light, so they can't follow that. Renderers that do (path
tracers and photon mappers) trace light from the light's side as well.

## In the full program

`traceRay` in [Renderer.cpp](../../src/render/Renderer.cpp) uses Fresnel's
exact equations instead of Schlick's approximation. Light going into glass is
tinted by its color, and shadows through glass lose the reflected part at
each surface and take on the tint. Flat shapes, which have no inside, act as
thin panes of glass that let light through without bending it. In the scene
file, the transparency and refractive index follow a material's reflectivity
([the format](../scene-format.md#materials)).
[How it works](../how-it-works.md#9-glass-refraction) has the details, and
[20_glass.txt](../../input/tutorial/20_glass.txt) and
[marbles.txt](../../input/gallery/marbles.txt) put them to use.

## Exercises

1. Set the glass's `refractiveIndex` to 1, 1.33 (water) and 2.42 (diamond).
   What happens at 1?
2. Set `kMaxDepth` to 1, then 2. Why does the glass ball go dark?
3. **Colored glass.** Make a green glass ball. Light going through should be
   tinted green. Where in the code should the tint go: on the way in, on the
   way out, or both?
4. **Fresnel's equations.** Replace Schlick's approximation with the exact
   equations, and compare:
   `rs = (n1 cos θ1 − n2 cos θ2) / (n1 cos θ1 + n2 cos θ2)`,
   `rp = (n2 cos θ1 − n1 cos θ2) / (n2 cos θ1 + n1 cos θ2)`, and the
   fraction reflected is `(rs² + rp²) / 2`.
5. **A hollow ball.** Put a smaller ball of air (index 1, transparency 1)
   inside the glass ball. What do you have to change so that a ray inside the
   glass knows it's going from glass into air when it hits the inner ball?

<details>
<summary>Hint for 1</summary>

At 1 there is no bending and, head on, no reflection: the ball nearly
disappears. What's left is its highlight, the 10% that isn't transparent,
and a reflection at the very edge, where Schlick's formula still climbs
toward 1. Diamond bends so strongly that the picture in the ball shrinks. In
a cut diamond, much of the light reflects inside several times before getting
out, which is why diamonds sparkle.
</details>

<details>
<summary>Hint for 2</summary>

A ray needs two crossings to get through a ball: in at depth 0 and out at
depth 1. With `kMaxDepth` at 1, the ray inside the ball can't go on, and
`trace` returns only the glass's own color, which is nearly black. At 2 the
ball works, but light reflected inside it runs out, so it looks flatter than
at 5.
</details>

<details>
<summary>Hint for 3</summary>

Tint on the way in: multiply `through` by the color when the ray is not
`inside`. Tinting both ways tints twice. A more realistic tint depends on how
far the light travels inside the glass, so thick glass is darker than thin:
multiply by `color^distance` on the way out (this is Beer's law). For that,
the distance is the `t` of the hit on the way out.
</details>

<details>
<summary>Hint for 4</summary>

The two agree head-on and differ by a few percent at most angles, most near
the angle where total internal reflection starts. In this scene the
difference is hard to see.
</details>

<details>
<summary>Hint for 5</summary>

Each hit needs to know the index on *both* sides of the surface, not just
"this material, and air". One way is to give the material an inside index
and an outside index. Another is to keep track, along each ray, of the
materials it is inside.
</details>
