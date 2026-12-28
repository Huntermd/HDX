#include "EncodedTiles.h"
#include <algorithm>
#include <random>

static constexpr Pixel symbols[] = {
    {255, 82, 82}, {49, 214, 165}, {49, 82, 198}, {255, 231, 107}
};

EncodedTiles::EncodedTiles(uint32_t seed) {
    std::mt19937 rng(seed);
    for (auto& pattern : patterns)
        for (auto& pixel : pattern) pixel = rng() & 3;
}

TileMatch EncodedTiles::match(const uint16_t* pixels, int stride, uint64_t visible) const {
    TileMatch best;
    if (!pixels || stride < 8 || !visible) return best;
    uint16_t colors[4];
    for (int i = 0; i < 4; ++i) colors[i] = bgr(symbols[i]);
    int samples[64], n = 0;
    for (int i = 0; i < 64; ++i)
        if ((visible >> i) & 1) samples[n++] = i;
    for (int id = 0; id < count; ++id) {
        // XOR reverses the three column bits and/or the three row bits.
        for (int flip : {0, 7, 56, 63}) {
            int errors = 0;
            for (int j = 0; j < n && errors < best.runnerUp; ++j) {
                const int i = samples[j];
                errors += (pixels[(i / 8) * stride + i % 8] & 0x7fff) != colors[patterns[id][i ^ flip]];
            }
            if (errors < best.errors) {
                best = {id, bool(flip & 7), bool(flip & 56), errors, best.errors};
            } else {
                best.runnerUp = std::min(best.runnerUp, errors);
            }
        }
    }
    return best;
}

bool Scene::encodedBackground(const EncodedTiles& tiles) {
    Centroid palette[256]{};
    for (int i = 0; i < 4; ++i) palette[i + 1].pixel = symbols[i];
    std::vector<Pixel> pixels(240 * 160);
    for (int id = 0; id < tiles.count; ++id) {
        for (int i = 0; i < 64; ++i) {
            const int x = (id % 30) * 8 + i % 8;
            const int y = (id / 30) * 8 + i / 8;
            pixels[y * 240 + x] = symbols[tiles.patterns[id][i]];
        }
    }
    Scene next;
    next.bgLayers[0].loadPixels(pixels.data(), 240, 160, palette);
    if (config.sharedPalette) {
        next.globalBGPalette = new Centroid[256];
        std::copy_n(palette, 256, next.globalBGPalette);
    }
    replaceLayers(next);
    return true;
}

bool GBASystem::encodedBackground(const EncodedTiles& tiles) {
    if (!scene.encodedBackground(tiles)) return false;
    generateData();
    return (data.registers[1] & 1) != 0;
}
