#include "image/Png.h"

#include <algorithm>
#include <array>
#include <cstring>

namespace rt::png {

namespace {

std::array<std::uint32_t, 256> makeCrcTable() {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t n = 0; n < 256; ++n) {
        std::uint32_t c = n;
        for (int k = 0; k < 8; ++k) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        table[n] = c;
    }
    return table;
}

void putU32BigEndian(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>(v >> 24));
    out.push_back(static_cast<std::uint8_t>(v >> 16));
    out.push_back(static_cast<std::uint8_t>(v >> 8));
    out.push_back(static_cast<std::uint8_t>(v));
}

void writeChunk(std::vector<std::uint8_t>& out, const char type[4], const std::vector<std::uint8_t>& data) {
    putU32BigEndian(out, static_cast<std::uint32_t>(data.size()));
    const std::size_t typeStart = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    // The CRC covers the type and the data, not the length.
    putU32BigEndian(out, crc32(out.data() + typeStart, out.size() - typeStart));
}

}  // namespace

std::uint32_t crc32(const std::uint8_t* data, std::size_t size, std::uint32_t crc) {
    static const auto table = makeCrcTable();
    crc = ~crc;
    for (std::size_t i = 0; i < size; ++i) crc = table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    return ~crc;
}

std::uint32_t adler32(const std::uint8_t* data, std::size_t size) {
    constexpr std::uint32_t kMod = 65521;  // largest prime below 2^16
    std::uint32_t a = 1, b = 0;
    for (std::size_t i = 0; i < size; ++i) {
        a = (a + data[i]) % kMod;
        b = (b + a) % kMod;
    }
    return (b << 16) | a;
}

std::vector<std::uint8_t> encodeRGB8(const std::uint8_t* rgb, int width, int height) {
    const std::size_t rowBytes = static_cast<std::size_t>(width) * 3;

    // 1. Raw image data: each row is prefixed by a "filter type" byte.
    //    0 = no filter (filters help compression, which we are not doing).
    std::vector<std::uint8_t> raw;
    raw.reserve((rowBytes + 1) * static_cast<std::size_t>(height));
    for (int y = 0; y < height; ++y) {
        raw.push_back(0);
        const std::uint8_t* row = rgb + static_cast<std::size_t>(y) * rowBytes;
        raw.insert(raw.end(), row, row + rowBytes);
    }

    // 2. Wrap it in a zlib stream made of uncompressed DEFLATE blocks, each
    //    at most 65535 bytes: [final-flag] [LEN] [~LEN] [LEN bytes of data].
    std::vector<std::uint8_t> zlib = {0x78, 0x01};  // zlib header: deflate, no preset dictionary
    std::size_t offset = 0;
    do {
        const std::size_t len = std::min<std::size_t>(65535, raw.size() - offset);
        const bool last = offset + len == raw.size();
        zlib.push_back(last ? 1 : 0);
        zlib.push_back(static_cast<std::uint8_t>(len & 0xFF));
        zlib.push_back(static_cast<std::uint8_t>(len >> 8));
        zlib.push_back(static_cast<std::uint8_t>(~len & 0xFF));
        zlib.push_back(static_cast<std::uint8_t>((~len >> 8) & 0xFF));
        zlib.insert(zlib.end(), raw.begin() + static_cast<std::ptrdiff_t>(offset),
                    raw.begin() + static_cast<std::ptrdiff_t>(offset + len));
        offset += len;
    } while (offset < raw.size());
    putU32BigEndian(zlib, adler32(raw.data(), raw.size()));

    // 3. Assemble the file.
    std::vector<std::uint8_t> out = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};

    std::vector<std::uint8_t> ihdr;
    putU32BigEndian(ihdr, static_cast<std::uint32_t>(width));
    putU32BigEndian(ihdr, static_cast<std::uint32_t>(height));
    ihdr.push_back(8);  // bits per channel
    ihdr.push_back(2);  // color type 2 = RGB
    ihdr.push_back(0);  // compression method (always 0 = deflate)
    ihdr.push_back(0);  // filter method (always 0)
    ihdr.push_back(0);  // no interlacing
    writeChunk(out, "IHDR", ihdr);
    writeChunk(out, "IDAT", zlib);
    writeChunk(out, "IEND", {});
    return out;
}

}  // namespace rt::png
