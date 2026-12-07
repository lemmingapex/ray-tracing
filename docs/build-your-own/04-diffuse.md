# 4. Diffuse light

[Tutorial home](README.md) · Previous: [3. Hit a sphere](03-sphere.md) · Next: [5. The Phong lighting model](05-phong.md)

A light now shines on the sphere. Points that face the light are bright and
points turned away are dark, and the flat disk turns into a ball.

![A red ball lit from the upper left, fading to black on its lower right](images/step04.png)

Program: [steps/04_diffuse.cpp](../../steps/04_diffuse.cpp) ·
Compare: `diff -u steps/03_sphere.cpp steps/04_diffuse.cpp`

## Where did we hit, and which way does it face?

`hitSphere` gives us `t`. The point that was hit is `ray.at(t)`. To shade it
we need the surface's **normal**: the unit vector perpendicular to the
surface, pointing out of it. For a sphere it points from the center straight
through the point, and dividing by the radius makes it unit length:

```cpp
Point point = ray.at(*t);
Vec3 normal = (point - center) / radius;  // unit length, pointing out
```

Every shape needs a normal. It is how the renderer knows which way the
surface faces at each point, and almost every lighting calculation uses it.

## Lambert's cosine law

Hold a flashlight straight at a wall and you get a small, bright circle. Tilt
the flashlight and the same light spreads into a long, dimmer oval. The
amount of light falling on each bit of surface goes down as the surface turns
away from the light, in proportion to the **cosine** of the angle θ between
the normal and the direction to the light:

```
brightness = cos θ = N · L
```

where `N` is the unit normal and `L` the unit vector from the point toward
the light. Both must be unit vectors for the dot product to be the cosine.

```
        L   N
         \  |
          \θ|
           \|
   ─────────●─────────  surface
```

When the surface faces the light, θ = 0 and the brightness is 1. Edge-on,
θ = 90° and it is 0. Past 90° the cosine goes negative: the light is behind
the surface. Negative light makes no sense, so we clamp it to 0.

This is called **diffuse** or **Lambertian** reflection. It models matte
surfaces like chalk, paper and unpolished wood, which scatter light equally in
all directions, so their brightness doesn't depend on where you look from.

```cpp
const Point light{-20, 40, 30};  // high up, to the left and behind the camera
...
Vec3 toLight = normalize(light - point);
double brightness = std::max(0.0, dot(normal, toLight));
return Color{0.9, 0.15, 0.1} * brightness;
```

The light is a single point, far away up and to the left, rather like a sun.

## What's still wrong

The side away from the light is pitch black, and the ball looks like chalk
under a single harsh lamp. In the real world, light bounces off the walls and
the ground, so nothing is completely black. Shiny things also have
highlights. The next chapter adds both.

## Exercises

1. Move the light to the right of the camera, then behind the sphere. What do
   you see when the light is directly behind?
2. Color the sphere by its normal instead of lighting it: `(N + (1, 1, 1)) * 0.5`.
   Which colors appear where? This is a classic debugging view; the full
   program offers it as `-m normals`.
3. Remove the `normalize` from `toLight`. What changes, and why?
4. Real point lights get dimmer with distance, by 1/d². Add that, with the
   light at `(-2, 3, 2)`. Why does the far side of the ball look about the
   same as before?

<details>
<summary>Hint for 1</summary>

Directly behind, the light only reaches the half of the sphere you can't see,
so the ball becomes a black disk. Only a thin rim, the part you see edge-on,
might catch a little light.
</details>

<details>
<summary>Hint for 2</summary>

Each normal component runs from −1 to 1, so `(N + 1) / 2` maps it to 0 to 1.
Red shows where the normal points right (+x), green where it points up
(+y), and blue where it points toward you (+z).
</details>

<details>
<summary>Hint for 3</summary>

`toLight` is then about 50 units long, so the dot product is about 50 times
too big. Even the blue channel, 0.1, passes 1 once the dot product passes 10,
so most of the lit side burns out to white, and it ends in a sharp edge
where the dot product drops to 0.
</details>

<details>
<summary>Hint for 4</summary>

Brightness becomes `intensity * N·L / d²`, where `d = length(light - point)`.
You'll need a large intensity, around 10, for a light about 3 units away.
The side facing away from the light was already black, and 1/d² can only
make it darker. Falloff makes the most difference across large scenes.
</details>
