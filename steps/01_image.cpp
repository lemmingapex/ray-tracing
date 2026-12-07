// Step 1: make a picture.
//
// Before tracing any rays we need a way to see results. This program fills
// an image with a color gradient and saves it as a PNG: red grows from left
// to right and green from bottom to top.
//
// Chapter: docs/build-your-own/01-image.md
// Build:   c++ -std=c++17 -O2 -o step01 01_image.cpp
// Run:     ./step01 [output.png]

#include "png.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

// Converts a color channel from the range 0..1 to a byte, 0..255. Values
// outside 0..1 are clamped, so a too-bright pixel becomes white instead of
// wrapping around to black.
unsigned char toByte(double value) {
    return static_cast<unsigned char>(255.99 * std::clamp(value, 0.0, 1.0));
}

int main(int argc, char** argv) {
    const std::string path = argc > 1 ? argv[1] : "step01.png";
    const int width = 640, height = 360;

    // Three bytes per pixel (red, green, blue), row by row from the top.
    std::vector<unsigned char> pixels;
    pixels.reserve(static_cast<std::size_t>(width) * height * 3);
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            double red = double(col) / (width - 1);               // 0 at the left, 1 at the right
            double green = double(height - 1 - row) / (height - 1);  // 0 at the bottom, 1 at the top
            double blue = 0.25;
            pixels.push_back(toByte(red));
            pixels.push_back(toByte(green));
            pixels.push_back(toByte(blue));
        }
    }

    if (!png::write(path, width, height, pixels)) {
        std::fprintf(stderr, "could not write %s\n", path.c_str());
        return 1;
    }
    std::printf("wrote %s\n", path.c_str());
    return 0;
}
