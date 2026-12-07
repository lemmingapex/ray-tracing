# 9. Anti-aliasing

[Tutorial home](README.md) · Previous: [8. Reflections](08-reflections.md) · Next: [10. Triangles](10-triangles.md)

Look closely at the edges in the last picture and you'll see stair steps,
known as **jaggies**. Each pixel asks one yes-or-no question ("what's at my
center?"), so a pixel that is half ball and half floor still comes out all
ball or all floor. The fix is to ask more questions per pixel and average
the answers.

![The finished scene from chapter 8 with smooth edges](images/step09.png)

Program: [steps/09_antialiasing.cpp](../../steps/09_antialiasing.cpp) ·
Compare: `diff -u steps/08_reflections.cpp steps/09_antialiasing.cpp`

## Several rays per pixel

Split each pixel into a grid of `kSamples × kSamples` cells, send one ray
through the center of each cell, and average the colors:

```cpp
Color sum;
for (int i = 0; i < kSamples; ++i) {
    for (int j = 0; j < kSamples; ++j) {
        double u = (col + (j + 0.5) / kSamples) / width;
        double v = 1 - (row + (i + 0.5) / kSamples) / height;
        sum = sum + trace(scene, camera.rayThrough(u, v), 0);
    }
}
addPixel(pixels, sum / (kSamples * kSamples));
```

`(j + 0.5) / kSamples` is the center of cell `j` within the pixel, a
fraction between 0 and 1. With `kSamples = 1` it is 0.5, the pixel's center,
as before.

A pixel that is 4 cells ball and 5 cells floor now gets 4/9 of the ball's
color and 5/9 of the floor's. The edge becomes a smooth ramp of in-between
colors, which the eye reads as a smooth edge. Here is a close-up of the red
ball's edge with one ray per pixel (left) and nine (right):

![A magnified edge of the red ball: stair-stepped with one ray per pixel, smooth with nine](images/antialiasing_zoom.png)

## The cost

Nine rays per pixel means nine times the work, and every one of those rays
can spawn shadow rays and reflections too. That is the usual trade in
rendering: quality costs rays. The full program makes it a command-line
option (`-a 3` for 3 × 3) so you can render fast previews and slow final
images.

## Why "aliasing"?

The name comes from signal processing. A picture is a continuous thing, and
pixels sample it at regular points. Detail finer than the spacing between
samples can't be represented, and instead of disappearing it shows up
disguised as something else: an *alias*. Stair steps are one alias. Another
is the shimmering moiré pattern you get on a distant checkerboard, where the
squares are smaller than a pixel. Taking more samples per pixel pushes the
problem to finer detail; it never removes it completely.

## Gamma

While we're making images look right: our color values are *linear*.
Doubling a value means twice the light. Image files, though, are normally
read as **sRGB**, where the byte values are spaced to match how eyes judge
brightness, not physical light. Treating linear values as sRGB makes
mid-tones too dark and soft shading look harsh. Exercise 3 fixes that.

## Exercises

1. Try `kSamples` of 2, 4 and 8. Time each run. Where do you stop seeing a
   difference?
2. **Jittered sampling.** Instead of the center of each cell, use a random
   point inside it. Compare a close-up of an edge with the grid version.
3. **Gamma correction.** Before converting to a byte, raise each channel to
   the power 1/2.2 (`std::pow(value, 1 / 2.2)`). Compare the shadows and
   the falloff on the balls. You may want to dim the ambient terms afterwards.
4. **Adaptive sampling.** Most pixels are nowhere near an edge, and nine rays
   give the same answer as one. Trace the four corners of each pixel first,
   and only take more samples if they disagree by more than some threshold.

<details>
<summary>Hint for 1</summary>

The time grows with `kSamples²`. Edges stop improving visibly around 4 × 4
for most scenes; fine patterns such as a distant checkerboard benefit from
more.
</details>

<details>
<summary>Hint for 2</summary>

`std::mt19937 rng;` and `std::uniform_real_distribution<double> random01(0, 1);`
then use `(j + random01(rng)) / kSamples`. Jittering turns regular patterns
of error into slight noise, which the eye finds less distracting than
patterns.
</details>

<details>
<summary>Hint for 3</summary>

Gamma brightens the mid-tones a lot: `0.2` becomes about `0.48`. The dark
sides of the balls and the shadows lighten the most. Many renderers do all
their math in linear values and apply gamma only when writing the file, as
here.
</details>
