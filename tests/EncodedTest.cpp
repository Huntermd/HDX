#include "EncodedTiles.h"
#include <stdexcept>

int main() {
    EncodedTiles tiles(12345);
    GBASystem gba;
    if (!gba.encodedBackground(tiles)) throw std::runtime_error("Generation failed");
    const auto& data = gba.getData();
    uint16_t pixels[64];
    for (int id = 0; id < 600; ++id) {
        const int entry = TILEMAP_OFFSET + 2 * ((id / 30) * 32 + id % 30);
        const int tile = data.vram[entry] | (data.vram[entry + 1] << 8);
        if (tile >= 600) throw std::runtime_error("Unexpected tile index");
        for (int i = 0; i < 64; ++i) {
            int index = data.vram[tile * 64 + i] * 2;
            pixels[i ^ 63] = data.paletteRam[index] | (data.paletteRam[index + 1] << 8);
        }
        auto match = tiles.match(pixels, 8, 0x0f0f0f0f);
        if (!match.unique() || match.id != id || !match.hflip || !match.vflip || match.errors)
            throw std::runtime_error("Partial tile mismatch");
    }
    if (tiles.match(pixels, 8, 1).unique() || tiles.match(pixels, 8, 0).unique())
        throw std::runtime_error("Insufficient evidence");
}
