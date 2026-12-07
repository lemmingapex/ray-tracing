#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "image/Image.h"
#include "image/Png.h"
#include "test.h"

using namespace rt;

namespace {

std::vector<std::uint8_t> readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::uint32_t readU32BigEndian(const std::vector<std::uint8_t>& b, std::size_t at) {
    return (std::uint32_t{b[at]} << 24) | (std::uint32_t{b[at + 1]} << 16) | (std::uint32_t{b[at + 2]} << 8) |
           std::uint32_t{b[at + 3]};
}

std::string tempPath(const std::string& name) {
    const char* dir = std::getenv("TMPDIR");
    return std::string(dir ? dir : "/tmp") + "/raytrace_test_" + name;
}

}  // namespace

TEST(image_starts_black) {
    // Pixels no ray hits are never written, so they must start out black
    // rather than as whatever happened to be in memory.
    const Image img(4, 3);
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 4; ++x) CHECK_VEC_NEAR(img.at(x, y), Color(0.0), 0);
}

TEST(image_to_byte) {
    CHECK_EQ(int(Image::toByte(0.0)), 0);
    CHECK_EQ(int(Image::toByte(1.0)), 255);
    CHECK_EQ(int(Image::toByte(0.5)), 128);
    CHECK_EQ(int(Image::toByte(-3.0)), 0);
    CHECK_EQ(int(Image::toByte(7.0)), 255);
    CHECK_EQ(int(Image::toByte(std::nan(""))), 0);
}

TEST(image_layout_is_row_major_from_top) {
    Image img(2, 2);
    img.at(1, 0) = Color(1, 0, 0);  // top-right
    img.at(0, 1) = Color(0, 0, 1);  // bottom-left
    const auto bytes = img.toRGB8();
    CHECK_EQ(bytes.size(), 12u);
    CHECK_EQ(int(bytes[3]), 255);   // pixel 1 red
    CHECK_EQ(int(bytes[8]), 255);   // pixel 2 blue
}

TEST(checksums_match_reference_values) {
    const auto* digits = reinterpret_cast<const std::uint8_t*>("123456789");
    CHECK_EQ(png::crc32(digits, 9), 0xCBF43926u);  // the standard CRC-32 check value
    const auto* wiki = reinterpret_cast<const std::uint8_t*>("Wikipedia");
    CHECK_EQ(png::adler32(wiki, 9), 0x11E60398u);  // example from the Adler-32 article
}

TEST(png_structure) {
    const int w = 300, h = 250;  // big enough to need several stored blocks
    std::vector<std::uint8_t> rgb(static_cast<std::size_t>(w * h * 3));
    for (std::size_t i = 0; i < rgb.size(); ++i) rgb[i] = static_cast<std::uint8_t>(i * 7);
    const auto file = png::encodeRGB8(rgb.data(), w, h);

    const std::uint8_t signature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    CHECK(std::memcmp(file.data(), signature, 8) == 0);

    // Walk the chunks, verifying each CRC.
    std::size_t at = 8;
    std::vector<std::string> types;
    std::vector<std::uint8_t> zlib;
    while (at + 12 <= file.size()) {
        const std::uint32_t len = readU32BigEndian(file, at);
        const std::string type(file.begin() + static_cast<long>(at + 4), file.begin() + static_cast<long>(at + 8));
        types.push_back(type);
        const std::uint32_t crc = readU32BigEndian(file, at + 8 + len);
        CHECK_EQ(png::crc32(file.data() + at + 4, len + 4), crc);
        if (type == "IHDR") {
            CHECK_EQ(readU32BigEndian(file, at + 8), std::uint32_t(w));
            CHECK_EQ(readU32BigEndian(file, at + 12), std::uint32_t(h));
        }
        if (type == "IDAT") zlib.assign(file.begin() + static_cast<long>(at + 8), file.begin() + static_cast<long>(at + 8 + len));
        at += 12 + len;
    }
    CHECK_EQ(at, file.size());
    CHECK(types == (std::vector<std::string>{"IHDR", "IDAT", "IEND"}));

    // Decode the stored DEFLATE blocks and compare with the input pixels.
    CHECK_EQ(int(zlib[0]), 0x78);
    std::vector<std::uint8_t> raw;
    std::size_t z = 2;
    bool last = false;
    while (!last) {
        last = zlib[z] & 1;
        const std::size_t len = zlib[z + 1] | (zlib[z + 2] << 8);
        const std::size_t nlen = zlib[z + 3] | (zlib[z + 4] << 8);
        CHECK_EQ(len ^ 0xFFFFu, nlen);
        raw.insert(raw.end(), zlib.begin() + static_cast<long>(z + 5), zlib.begin() + static_cast<long>(z + 5 + len));
        z += 5 + len;
    }
    CHECK_EQ(readU32BigEndian(zlib, z), png::adler32(raw.data(), raw.size()));
    CHECK_EQ(raw.size(), static_cast<std::size_t>(h * (w * 3 + 1)));
    bool pixelsMatch = true;
    for (int y = 0; y < h; ++y) {
        pixelsMatch &= raw[static_cast<std::size_t>(y * (w * 3 + 1))] == 0;  // filter byte
        pixelsMatch &= std::memcmp(&raw[static_cast<std::size_t>(y * (w * 3 + 1) + 1)],
                                   &rgb[static_cast<std::size_t>(y * w * 3)], static_cast<std::size_t>(w * 3)) == 0;
    }
    CHECK(pixelsMatch);
}

TEST(write_png_file) {
    Image img(3, 2);
    img.at(0, 0) = Color(1, 0.5, 0);
    const std::string path = tempPath("test.png");
    CHECK(img.writePNG(path));
    // The file on disk is exactly what the encoder produces for these pixels.
    const auto rgb = img.toRGB8();
    CHECK(readFile(path) == png::encodeRGB8(rgb.data(), 3, 2));
    std::remove(path.c_str());
    CHECK(!img.writePNG("/nonexistent-dir/x.png"));
}
