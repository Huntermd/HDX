#pragma once
#include "HDXCore.h"
#include <array>

struct TileMatch {
    int id = -1;
    bool hflip = false, vflip = false;
    int errors = 65, runnerUp = 65;
    bool unique() const { return id >= 0 && errors < runnerUp; }
};

// Logical IDs refer to source positions before tile packing or deduplication.
class EncodedTiles {
public:
    static constexpr int count = 30 * 20;
    explicit EncodedTiles(uint32_t seed);
    // Bit 8*y+x marks a visible sample within the aligned 8x8 patch.
    TileMatch match(const uint16_t* pixels, int stride, uint64_t visible = UINT64_MAX) const;
private:
    friend class Scene;
    std::array<std::array<uint8_t, 64>, count> patterns;
};
