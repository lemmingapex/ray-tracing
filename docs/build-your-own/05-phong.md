# 5. The Phong lighting model

[Tutorial home](README.md) · Previous: [4. Diffuse light](04-diffuse.md) · Next: [6. A scene of many shapes](06-scene.md)

Two additions make the ball look much more real: a little light everywhere,
so the dark side isn't pitch black, and a highlight where the light glints
off the surface. Together with the diffuse light from the last chapter, these
make up the **Phong reflection model**, published by Bui Tuong Phong in 1975
and still the first lighting model most people learn.

![A glossy red ball with a white highlight on its upper left and a dim, not quite black, lower right](images/step05.png)

Program: [steps/05_phong.cpp](../../steps/05_phong.cpp) ·
Compare: `diff -u steps/04_diffuse.cpp steps/05_phong.cpp`

## Three terms

Phong's model adds up three kinds of light:

```
color = ambient                        light that has bounced around everywhere
      + diffuse  · (N·L)               matte light (chapter 4)
      + specular · (R·V)^shininess     the shiny highlight
```

The [full program's tutorial scene 02](../../input/tutorial/02_lighting_terms.txt)
shows each term on its own; see also
[how it works](../how-it-works.md#6-lighting-the-phong-model).

### Ambient

In a real room, light bounces off walls, floor and ceiling, so even surfaces
facing away from every lamp get some light. Simulating all those bounces is
expensive (it's what *path tracers* do). Phong's shortcut is to add a small,
constant amount of the surface's color everywhere. It is a crude
approximation, but it keeps shadows from being black holes.

### Specular

Shiny surfaces such as plastic, polished wood or a wet apple show a bright
spot, a blurry mirror image of the light. You see it where the light, bouncing
off the surface like a ball off a wall, heads straight for your eye.

To find it, reflect the direction to the light, `L`, about the normal. That
gives `R`, the direction a perfect mirror would send the light. The closer `R`
is to `V`, the direction toward the eye, the brighter the highlight:

```
         L    N    R
          \   |   /
           \  |  /     V (toward the eye)
            \ | /    /
             \|/   /
   ───────────●───────────
```

`R·V` is the cosine of the angle between them: 1 when the eye looks right down
the reflected beam. Raising it to a power, the **shininess**, makes the
highlight smaller and sharper: `0.9¹⁰ ≈ 0.35` but `0.9¹⁰⁰ ≈ 0.00003`. Values
around 10 look like rubber, 50–100 like plastic, and several hundred like
glass or polished metal.

Highlights are the color of the light (white here), not of the surface. On
plastic and paint, the highlight is light that bounced off the clear top
coat before it reached any pigment.

### Reflecting a vector

Mirroring a direction `d` about a unit normal `n` takes one line. Split `d`
into a part along `n`, which is `(d·n) n`, and the rest, which lies along the
surface. Flipping the part along `n` gives the mirror image:

```cpp
Vec3 reflect(Vec3 d, Vec3 n) { return d - n * (2 * dot(d, n)); }
```

We need the light's *incoming* direction, which is `−L`, so the highlight
uses `reflect(-toLight, normal)`. Chapter 8 uses the same function to bounce
rays off mirrors.

## Materials

Different surfaces mix the three terms differently, so a `Material` bundles
them up with the surface's color:

```cpp
struct Material {
    Color color;
    double ambient;    // how much color shows with no direct light at all
    double diffuse;    // strength of the matte, Lambert term
    double specular;   // strength of the shiny highlight
    double shininess;  // larger means a smaller, sharper highlight
};

struct Light {
    Point position;
    double intensity;  // 1 is full strength
};
```

And the model becomes a function:

```cpp
Color phong(const Material& material, Point point, Vec3 normal, Vec3 toEye, const Light& light) {
    Color color = material.color * material.ambient;
    Vec3 toLight = normalize(light.position - point);
    double diffuse = dot(normal, toLight);
    if (diffuse > 0) {  // otherwise the light is behind the surface
        Vec3 mirror = reflect(-toLight, normal);
        double specular = std::pow(std::max(0.0, dot(mirror, toEye)), material.shininess);
        Color white{1, 1, 1};
        color = color + (material.color * (material.diffuse * diffuse) +
                         white * (material.specular * specular)) * light.intensity;
    }
    return color;
}
```

`toEye` is the ray's direction reversed and normalized:
`-normalize(ray.direction)`.

The highlight is skipped when the light is behind the surface. Without that
check, a highlight could appear on the dark side of an object.

Notice that the result can exceed 1. At the center of the highlight, diffuse
plus specular add up to more than full brightness. That's fine: `toByte`
clamps it when the pixel is written.

## Exercises

1. Make the ball look like rubber (low shininess, weak specular), then like
   a pool ball (high shininess, strong specular). What else did you have to
   change to make it look like plastic rather than metal?
2. Change `Light::intensity` to a `Color`, so lights can be colored. Light the
   ball with a red light from the left and a blue one from the right.
3. **Blinn–Phong.** Instead of `R·V`, use `N·H` where `H = normalize(L + V)`,
   the direction halfway between the light and the eye. Compare the
   highlights. You'll need a higher shininess for the same size. Most
   real-time graphics used this variant for decades.
4. Metals tint their highlights with their own color. Add a `bool metal` to
   the material and use `material.color` instead of white for the specular
   term when it is set.

<details>
<summary>Hint for 1</summary>

A dark, saturated base color with a sharp white highlight reads as plastic.
For metal the highlight should take on the surface's color (exercise 4), and
the diffuse term should be weak.
</details>

<details>
<summary>Hint for 2</summary>

Multiply colors component by component: add
`Vec3 operator*(Vec3 a, Vec3 b)` returning `{a.x*b.x, a.y*b.y, a.z*b.z}`.
A red ball under a pure blue light looks black: it has no blue to reflect.
</details>

<details>
<summary>Hint for 3</summary>

`H` is the normal a mirror would need to reflect the light into the eye.
When `N` is close to `H`, the surface is close to being that mirror. A
shininess about four times the Phong value gives a similar highlight.
</details>
