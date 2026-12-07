#include "image/Image.h"

#include <cmath>
#include <fstream>
#include <stdexcept>

#include "image/Png.h"

namespace rt {

Image::Image(int width, int height) : width_(width), height_(height) {
    if (width <= 0 || height <= 0) throw std::invalid_argument("Image dimensions must be positive");
    pixels_.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), Color(0.0));
}

void Image::encodeGamma(double gamma) {
    const double exponent = 1.0 / gamma;
    for (Color& c : pixels_) {
        for (int i = 0; i < 3; ++i) c[i] = c[i] > 0.0 ? std::pow(c[i], exponent) : 0.0;
    }
}

std::uint8_t Image::toByte(double value) {
    // 1.0 maps to 255; round to nearest; NaN becomes 0 rather than garbage.
    if (!(value > 0.0)) return 0;
    if (value >= 1.0) return 255;
    return static_cast<std::uint8_t>(std::lround(value * 255.0));
}

std::vector<std::uint8_t> Image::toRGB8() const {
    std::vector<std::uint8_t> bytes;
    bytes.reserve(pixels_.size() * 3);
    for (const Color& c : pixels_) {
        bytes.push_back(toByte(c.x));
        bytes.push_back(toByte(c.y));
        bytes.push_back(toByte(c.z));
    }
    return bytes;
}

bool Image::writePNG(const std::string& path) const {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    const auto rgb = toRGB8();
    const auto file = png::encodeRGB8(rgb.data(), width_, height_);
    out.write(reinterpret_cast<const char*>(file.data()), static_cast<std::streamsize>(file.size()));
    return static_cast<bool>(out);
}

}  // namespace rt
