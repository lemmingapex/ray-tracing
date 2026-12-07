#pragma once
// Random: a small, fast generator of random numbers for sampling.
//
// Soft shadows pick points on a light at random. Each pixel sample gets its
// own generator, seeded from where it is in the image, so the picture is the
// same however the rows are shared among threads, and the same every run.

#include <cstdint>

namespace rt {

class Random {
public:
    explicit Random(std::uint64_t seed) : state_(seed) {}

    /// A generator for sample `sample` of pixel (x, y).
    static Random forPixel(int x, int y, int sample) {
        return Random((static_cast<std::uint64_t>(static_cast<std::uint32_t>(y)) << 40) ^
                      (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 16) ^
                      static_cast<std::uint64_t>(static_cast<std::uint32_t>(sample)));
    }

    /// A number in [0, 1).
    double uniform() { return static_cast<double>(next() >> 11) * 0x1.0p-53; }

private:
    // SplitMix64 (Sebastiano Vigna): add a constant, then scramble the bits.
    std::uint64_t next() {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    std::uint64_t state_;
};

}  // namespace rt
