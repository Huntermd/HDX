#pragma once
#include "HDXCore.h"
#include <array>
#include <map>

struct TileMatch {
    int id = -1;
    bool hflip = false, vflip = false;
    int errors = 65, runnerUp = 65;
    bool unique() const { return id >= 0 && errors < runnerUp; }
};

struct AlignmentResult {
    bool valid = false;
    int gridX = -1, gridY = -1;
    int scrollX = -1, scrollY = -1;
    int votes = 0, runnerUp = 0, totalVotes = 0;
    int misplaced = 0, flipped = 0, unknown = 0;
};

// Logical IDs refer to source positions before tile packing or deduplication.
class EncodedTiles {
public:
    static constexpr int count = 30 * 20;
    explicit EncodedTiles(uint32_t seed);
    // Infer translation from a 240x160 BGR555 frame of the 256x256 text map.
    AlignmentResult findAlignment(const uint16_t* framebuffer) const;
    // Bit 8*y+x marks a visible sample within the aligned 8x8 patch.
    TileMatch match(const uint16_t* pixels, int stride, uint64_t visible = UINT64_MAX) const;
private:
    friend class Scene;
    using Key = std::array<uint16_t, 8>; // Eight packed rows of two-bit symbols.
    struct Identity { int id, flip; };
    std::map<Key, Identity> dictionary;
    std::array<std::array<uint8_t, 64>, count> patterns;
};
