#include <algorithm>
#include "EncodedTiles.h"
#include <stdexcept>

int main() {
    EncodedTiles tiles(12345);
    GBASystem gba;
    if (!gba.encodedBackground(tiles)) throw std::runtime_error("Generation failed");
    const auto& data = gba.getData();
    std::vector<uint16_t> frame(240 * 160);
    uint16_t pixels[64];
    for (int id = 0; id < 600; ++id) {
        const int entry = TILEMAP_OFFSET + 2 * ((id / 30) * 32 + id % 30);
        const int tile = data.vram[entry] | (data.vram[entry + 1] << 8);
        if (tile >= 600) throw std::runtime_error("Unexpected tile index");
        for (int i = 0; i < 64; ++i) {
            int index = data.vram[tile * 64 + i] * 2;
            pixels[i ^ 63] = data.paletteRam[index] | (data.paletteRam[index + 1] << 8);
            frame[(id / 30 * 8 + i / 8) * 240 + id % 30 * 8 + i % 8] = pixels[i ^ 63];
        }
        auto match = tiles.match(pixels, 8, 0x0f0f0f0f);
        if (!match.unique() || match.id != id || !match.hflip || !match.vflip || match.errors)
            throw std::runtime_error("Partial tile mismatch");
    }
    if (tiles.match(pixels, 8, 1).unique() || tiles.match(pixels, 8, 0).unique())
        throw std::runtime_error("Insufficient evidence");

    std::vector<uint16_t> shifted(240 * 160);
    if (tiles.findAlignment(shifted.data()).valid)
        throw std::runtime_error("Blank frame matched");
    for (int y = 0; y < 158; ++y)
        for (int x = 0; x < 237; ++x)
            shifted[y * 240 + x] = frame[(y + 2) * 240 + x + 3];
    auto a = tiles.findAlignment(shifted.data());
    if (!a.valid || a.scrollX != 3 || a.scrollY != 2 || a.gridX != 5 || a.gridY != 6)
        throw std::runtime_error("Incorrect grid alignment");

    // Two equally supported translations must produce an inconclusive result.
    std::fill(shifted.begin(), shifted.end(), 0);
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 64; ++x)
            shifted[y * 240 + x] = frame[y * 240 + x + (x < 32 ? 8 : 16)];
    a = tiles.findAlignment(shifted.data());
    if (a.valid || a.votes != 4 || a.runnerUp != 4)
        throw std::runtime_error("Ambiguous alignment accepted");
}
