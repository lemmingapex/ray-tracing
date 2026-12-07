#pragma once
// Image: a grid of colors, and the code to save it to disk.

#include <cstdint>
#include <string>
#include <vector>

#include "math/Vec3.h"

namespace rt {

class Image {
public:
    /// A width x height image, every pixel initialized to black.
    Image(int width, int height);

    int width() const { return width_; }
    int height() const { return height_; }

    /// Pixel access. (0, 0) is the TOP-left corner, as in image files.
    Color& at(int x, int y) { return pixels_[index(x, y)]; }
    const Color& at(int x, int y) const { return pixels_[index(x, y)]; }

    /// Gamma-encodes every pixel: each channel c becomes c^(1/gamma).
    ///
    /// The renderer adds up light the way light adds up, so its values are
    /// proportional to the amount of light ("linear"). Screens and image
    /// files expect values spaced the way eyes see brightness, which is
    /// roughly linear^(1/2.2). Without this step, mid-tones come out too
    /// dark and shading falls off too quickly into shadow.
    void encodeGamma(double gamma);

    /// Converts a color channel (nominally 0..1) to a byte 0..255,
    /// clamping values outside the range.
    static std::uint8_t toByte(double value);

    /// Interleaved 8-bit RGB, row by row from the top: what file formats want.
    std::vector<std::uint8_t> toRGB8() const;

    /// Saves the image as a PNG file (see Png.h). Returns false on I/O failure.
    bool writePNG(const std::string& path) const;

private:
    std::size_t index(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x);
    }

    int width_;
    int height_;
    std::vector<Color> pixels_;
};

}  // namespace rt
