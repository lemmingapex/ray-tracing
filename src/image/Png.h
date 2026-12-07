#pragma once
// A minimal, dependency-free PNG encoder.
//
// A PNG file is an 8-byte signature followed by "chunks", each with a length,
// a 4-letter type, data, and a CRC-32 checksum:
//   IHDR  width, height, bit depth, color type
//   IDAT  the pixels, wrapped in a zlib stream
//   IEND  end marker
// Real encoders compress the zlib stream with DEFLATE. This one uses
// DEFLATE's "stored" (uncompressed) blocks, which keeps the code short; the
// files are as large as the raw pixels (3 bytes each) but open anywhere.

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rt::png {

/// CRC-32 (the checksum used by PNG chunks, zip and Ethernet).
std::uint32_t crc32(const std::uint8_t* data, std::size_t size, std::uint32_t crc = 0);

/// Adler-32 (the checksum at the end of a zlib stream).
std::uint32_t adler32(const std::uint8_t* data, std::size_t size);

/// Encodes 8-bit interleaved RGB pixels (width * height * 3 bytes) as a PNG file.
std::vector<std::uint8_t> encodeRGB8(const std::uint8_t* rgb, int width, int height);

}  // namespace rt::png
