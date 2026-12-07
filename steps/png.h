#pragma once
// png.h: save an image as a PNG file, with no libraries.
//
// You don't need to read this file to follow the tutorial. Saving a picture
// is plumbing, not ray tracing. Include it and call png::write().
//
// How it works, briefly: a PNG file is a signature followed by "chunks". The
// IHDR chunk gives the size and pixel format, IDAT holds the pixels and IEND
// marks the end. The pixels are stored with zlib compression, but zlib allows
// "stored" blocks that are not compressed at all, which is what this writer
// uses. The files come out large, but the code stays short. Each chunk ends
// with a CRC-32 checksum, and the zlib data with an Adler-32 checksum.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace png {

/// CRC-32 checksum of `n` bytes. Pass a previous result as `crc` to continue it.
inline std::uint32_t crc32(const unsigned char* data, std::size_t n, std::uint32_t crc = 0) {
    crc = ~crc;
    for (std::size_t i = 0; i < n; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

/// Adler-32 checksum, used by zlib.
inline std::uint32_t adler32(const std::vector<unsigned char>& data) {
    std::uint32_t a = 1, b = 0;
    for (unsigned char byte : data) {
        a = (a + byte) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

inline void putBigEndian32(std::vector<unsigned char>& out, std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) out.push_back(static_cast<unsigned char>(value >> shift));
}

/// Writes `rgb` (3 bytes per pixel: red, green, blue; rows from the top of
/// the image down) to `path`. Returns false if the file cannot be written.
inline bool write(const std::string& path, int width, int height, const std::vector<unsigned char>& rgb) {
    // Each row of pixels starts with a "filter type" byte; 0 means none.
    const std::size_t rowBytes = static_cast<std::size_t>(width) * 3;
    std::vector<unsigned char> raw;
    raw.reserve((rowBytes + 1) * static_cast<std::size_t>(height));
    for (int y = 0; y < height; ++y) {
        raw.push_back(0);
        const auto row = rgb.begin() + static_cast<std::ptrdiff_t>(rowBytes * static_cast<std::size_t>(y));
        raw.insert(raw.end(), row, row + static_cast<std::ptrdiff_t>(rowBytes));
    }

    // zlib: a 2-byte header, stored blocks of up to 65535 bytes, a checksum.
    std::vector<unsigned char> zlib{0x78, 0x01};
    std::size_t pos = 0;
    do {
        const std::size_t n = std::min<std::size_t>(65535, raw.size() - pos);
        const bool last = pos + n == raw.size();
        zlib.push_back(last ? 1 : 0);  // block header: "final block?" and type 0 (stored)
        zlib.push_back(static_cast<unsigned char>(n & 0xFF));
        zlib.push_back(static_cast<unsigned char>(n >> 8));
        zlib.push_back(static_cast<unsigned char>(~n & 0xFF));  // the length again, inverted
        zlib.push_back(static_cast<unsigned char>((~n >> 8) & 0xFF));
        zlib.insert(zlib.end(), raw.begin() + static_cast<std::ptrdiff_t>(pos),
                    raw.begin() + static_cast<std::ptrdiff_t>(pos + n));
        pos += n;
    } while (pos < raw.size());
    putBigEndian32(zlib, adler32(raw));

    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (!file) return false;
    auto chunk = [file](const char* type, const std::vector<unsigned char>& data) {
        std::vector<unsigned char> bytes;
        putBigEndian32(bytes, static_cast<std::uint32_t>(data.size()));
        bytes.insert(bytes.end(), type, type + 4);
        bytes.insert(bytes.end(), data.begin(), data.end());
        putBigEndian32(bytes, crc32(bytes.data() + 4, bytes.size() - 4));  // covers type and data
        std::fwrite(bytes.data(), 1, bytes.size(), file);
    };
    const unsigned char signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    std::fwrite(signature, 1, sizeof signature, file);

    std::vector<unsigned char> header;
    putBigEndian32(header, static_cast<std::uint32_t>(width));
    putBigEndian32(header, static_cast<std::uint32_t>(height));
    header.insert(header.end(), {8, 2, 0, 0, 0});  // 8 bits per channel, RGB, defaults
    chunk("IHDR", header);
    chunk("IDAT", zlib);
    chunk("IEND", {});
    return std::fclose(file) == 0;
}

}  // namespace png
