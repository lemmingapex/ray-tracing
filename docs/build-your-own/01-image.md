# 1. Make a picture

[Tutorial home](README.md) · Next: [2. A camera that shoots rays](02-camera.md)

A ray tracer's job is to decide the color of every pixel in an image. Before
deciding anything, we need a way to store pixels and look at them. This
chapter makes an image, fills it with a color gradient and saves it.

![A gradient: black at the bottom left, red at the bottom right, green at the top left and yellow at the top right](images/step01.png)

Program: [steps/01_image.cpp](../../steps/01_image.cpp)

## Pixels and colors

An image is a grid of pixels, `width` across and `height` down. Each pixel's
color is three numbers: how much red, green and blue light it gives off.
Screens mix these three primaries: red and green make yellow, all three make
white, none makes black.

While computing, we keep each channel as a `double` from 0 (none) to 1 (full
brightness). Real numbers are easier to do math with than bytes, and they let
lighting add up to more than 1 without losing information on the way. Only at
the very end do we convert each channel to a byte from 0 to 255:

```cpp
unsigned char toByte(double value) {
    return static_cast<unsigned char>(255.99 * std::clamp(value, 0.0, 1.0));
}
```

Two details matter here:

- **Clamping.** Bright highlights can come out above 1. Converting 1.3 × 255.99
  straight to a byte would wrap around to a small number, and the brightest
  spot in the picture would turn dark. `std::clamp` caps it at 1 (white).
  The [debugging guide](../debugging.md#bright-spots-turn-dark-or-strangely-colored)
  shows what happens without it.
- **255.99, not 255.** Converting to an integer rounds down, so with 255 only
  an exact 1.0 would reach 255. With 255.99, the top 1/256 of the range maps
  to 255 and every byte value gets a fair share.

## The pixel loop

The image is a `std::vector` of bytes: three per pixel, row by row, starting
with the top row. That's the order PNG files (and most image formats) use.

```cpp
for (int row = 0; row < height; ++row) {
    for (int col = 0; col < width; ++col) {
        double red = double(col) / (width - 1);                  // 0 at the left, 1 at the right
        double green = double(height - 1 - row) / (height - 1);  // 0 at the bottom, 1 at the top
        double blue = 0.25;
        pixels.push_back(toByte(red));
        pixels.push_back(toByte(green));
        pixels.push_back(toByte(blue));
    }
}
```

Rows count *down* from the top, but we usually think of "up" as positive, so
green uses `height - 1 - row` to be brightest at the top. This flip comes back
in the next chapter.

This loop is the skeleton of every ray tracer: for each pixel, work out a
color. The rest of the tutorial replaces the three lines that make up a
color with something more interesting.

## Saving the file

`png::write(path, width, height, pixels)` from [png.h](../../steps/png.h)
writes the bytes as a PNG file that any browser or image viewer can open. You
don't need to read it to follow the tutorial. If you are curious, it is about
100 lines: a PNG is a signature followed by "chunks", and the pixel data is
stored with zlib's uncompressed mode, which keeps the code short at the cost
of big files.

## Build and run

```sh
c++ -std=c++17 -O2 -o step01 steps/01_image.cpp
./step01            # writes step01.png
./step01 hello.png  # or choose the name
```

## Exercises

1. Make the gradient run from blue at the top to white at the bottom.
2. Draw a checkerboard of 40-pixel squares.
3. Draw a filled circle of radius 100 pixels in the middle of the image.
4. Change the image to 800 × 800. Which lines did you have to change?

<details>
<summary>Hint for 2</summary>

A pixel is in a "dark" square when `(col / 40 + row / 40) % 2 == 0`, using
integer division.
</details>

<details>
<summary>Hint for 3</summary>

A pixel is inside when `(col - cx)² + (row - cy)² < 100²`, where `(cx, cy)` is
the center pixel. Keep this one in mind: in chapter 3, hitting a sphere turns
out to be the same kind of test, one dimension up.
</details>

<details>
<summary>Hint for 4</summary>

Only `width` and `height`. If you had to change anything else, look for a
number that should have been written in terms of them.
</details>
