# 12. Gamma

[Tutorial home](README.md) · Previous: [11. Shapes in their own frames](11-frames.md) · Next: [13. Soft shadows](13-soft-shadows.md)

The ray tracer from chapter 11 computes the right amounts of light and then
shows them wrongly. A screen doesn't turn the number `0.5` into half of its
light; it gives out much less. This chapter fixes that with two small
conversions, one when the picture is written and one when colors are chosen.
Nothing else changes, but shading now fades into shadow the way it does in a
photograph.

![The same scene as chapter 11, with softer, wider shading on the balls and lighter shadows](images/step12.png)

Program: [steps/12_gamma.cpp](../../steps/12_gamma.cpp) ·
Compare: `diff -u steps/11_frames.cpp steps/12_gamma.cpp`

## Two kinds of numbers

The numbers inside the ray tracer are **amounts of light**. They add up the
way light does: two lights of strength 0.4 give 0.8, and a pixel that is
half white and half black averages to 0.5, half the light of white.

The numbers in an image file are **screen values**. A screen showing the
value `v` (from 0 to 1) gives out about `v^2.2` of its full light. The
exponent is called **gamma**:

| Screen value | Light given out |
| --- | --- |
| 1 | 1 |
| 0.73 | 0.5 |
| 0.5 | 0.22 |
| 0.2 | 0.03 |

Screens work this way for a good reason. Eyes are much better at telling
dark shades apart than bright ones. An image file has only 256 steps per
color, and spacing them by how bright they *look*, rather than by how much
light they stand for, puts more of the steps where eyes can tell them apart.

Until now, the ray tracer wrote amounts of light as if they were screen
values. A point that should get half the light got `0.5`, and the screen
showed it at 22%. Every mid-tone came out too dark, so the shading on the
balls fell off into black too soon.

## Encoding on the way out

The fix is to undo the screen's curve before it is applied: raise each value
to the power `1/2.2`. The screen then raises it to the power 2.2, and what
comes out is the light we computed. This is **gamma encoding**, and it goes
in `toByte`, the last step before a value is written:

```cpp
const double kGamma = 2.2;

unsigned char toByte(double value) {
    double encoded = std::pow(std::clamp(value, 0.0, 1.0), 1 / kGamma);
    return static_cast<unsigned char>(255.99 * encoded);
}
```

Everything before `toByte` keeps working in amounts of light. That matters:
lighting adds light, and anti-aliasing averages it, and both are only right
on amounts of light. An edge pixel half covered by a white ball should get
half the light, which is the screen value 0.73, not 0.5. Without encoding,
anti-aliased edges look slightly too dark and too thin.

## Decoding on the way in

The colors in the scene were chosen by how they look on screen: `{0.9, 0.15,
0.1}` is a red that *looks* right when a screen shows it. Encoding would now
brighten it, along with everything else. So the chosen colors are converted
the other way first, into the amounts of light they stand for:

```cpp
// Colors are easiest to choose by how they look on screen, but the renderer
// needs the amount of light each one stands for: undo the screen's curve.
Color fromScreen(Color c) { return {std::pow(c.x, kGamma), std::pow(c.y, kGamma), std::pow(c.z, kGamma)}; }
```

`fromScreen` is applied to every material color and to the sky. A fully lit
surface facing the light then comes out on screen as exactly the color that
was chosen, and only the shading in between changes:

```cpp
const Material red{fromScreen({0.9, 0.15, 0.1}), 0.02, 0.8, 0.5, 60, 0};
```

The ambient strengths are much lower than before (0.02 instead of 0.1).
Encoding brightens dim values the most: an ambient level of 0.1 shows as
0.35, which washed out every shadow. The old values were chosen to look right
without encoding.

## What changes

Chapter 11 on the left, chapter 12 on the right:

![Two renders of the scene side by side: on the left the shading on the balls falls off quickly into dark; on the right it is wider and softer, and the shadows are lighter](images/gamma_compare.png)

- The light on each ball spreads further around it, and the dark side fades
  gradually instead of dropping into black.
- Shadows are lighter, because they get the fill light and the ambient light
  at their true strength.
- The colors of fully lit surfaces haven't changed: `fromScreen` and the
  encoding cancel there.

## The real curve

Image files are normally read as **sRGB**, whose curve is close to a power
of 2.2 but has a short straight piece near black (exercise 4). The plain power
is near enough that you won't see a difference in most pictures.

## In the full program

The full program has a `gamma` record in the scene file (see
[the format](../scene-format.md#gamma)), and
[Image.cpp](../../src/image/Image.cpp) applies it to the finished image in
`encodeGamma`. Scenes without one are written as computed, which suits
scenes whose colors were chosen by eye with no encoding.
[18_gamma.txt](../../input/tutorial/18_gamma.txt) shows a row of gray tiles
that double in light from one to the next; delete its `gamma` line to see
them without encoding.

## Exercises

1. Set `kGamma` to 1 and render. Both conversions now do nothing, so the
   picture should be chapter 11's. Is it? What is different, and why?
2. Fill the left half of a picture with rows that alternate black and white,
   one pixel each, and the right half with solid gray. Look at it from across
   the room. Which gray value matches the stripes: 0.5 or 0.73?
3. **Tone mapping.** The brightest highlights are clamped at 1 and flatten
   into white blobs. Instead of clamping, compress the light smoothly with
   `c / (1 + c)`, then encode. What happens to the highlights, and to the
   colors of lit surfaces? How would you make up for it?
4. **sRGB.** Replace the power with the exact sRGB curve: values up to
   0.0031308 are multiplied by 12.92, larger ones become
   `1.055 · c^(1/2.4) − 0.055`. Can you see a difference?

<details>
<summary>Hint for 1</summary>

The ambient strengths are still the new, lower ones, so the shadows and the
dark sides of the balls are darker than in chapter 11. The ambient level is
the one value that had to change, because it was chosen for the old, darker
display of mid-tones.
</details>

<details>
<summary>Hint for 2</summary>

The stripes give out half of white's light, and a screen does that at a value
of about 0.73. This is a classic way to check a screen's gamma. Scale the
picture to 100% when you view it, or the stripes get averaged by the viewer.
</details>

<details>
<summary>Hint for 3</summary>

`c / (1 + c)` never reaches 1, so highlights keep a little shape. It also
halves the light of a surface at 1, so everything gets darker; multiply by a
brightness factor (an *exposure*) first. Film-like tone mappers such as ACES
use an S-shaped curve to keep mid-tones close to where they were.
</details>

<details>
<summary>Hint for 4</summary>

Only the very darkest values differ, and by less than one step of 256 in
most of the picture. The straight piece exists to avoid the infinitely steep
start of a pure power curve.
</details>
