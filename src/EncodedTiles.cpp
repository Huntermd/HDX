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

    for (int id = 0; id < count; ++id) {
        for (int flip : {0, 7, 56, 63}) {
            Key key{};
            for (int i = 0; i < 64; ++i)
                key[i / 8] |= patterns[id][i ^ flip] << (2 * (i % 8));
            auto entry = dictionary.emplace(key, Identity{id, flip});
            if (!entry.second) entry.first->second.id = -1; // Ambiguous
        }
    }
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

AlignmentResult EncodedTiles::findAlignment(const uint16_t* framebuffer) const {
    AlignmentResult result;
    if (!framebuffer) return result;

    // Pack every horizontal eight-pixel window once. A fifth color invalidates it.
    constexpr int columns = 240 - 7;
    std::vector<int> rows(columns * 160);
    uint16_t colors[4];
    for (int i = 0; i < 4; ++i) colors[i] = bgr(symbols[i]);
    for (int y = 0; y < 160; ++y) {
        int valid = 0;
        uint16_t row = 0;
        for (int x = 0; x < 240; ++x) {
            int symbol = 0;
            while (symbol < 4 && colors[symbol] != (framebuffer[y * 240 + x] & 0x7fff))
                ++symbol;
            valid = symbol == 4 ? 0 : valid + 1;
            row = (row >> 2) | ((symbol & 3) << 14);
            if (x >= 7) rows[y * columns + x - 7] = valid >= 8 ? row : -1;
        }
    }
    auto identify = [&](int x, int y) -> Identity {
        Key key;
        for (int r = 0; r < 8; ++r) {
            int row = rows[(y + r) * columns + x];
            if (row < 0) return {-1, 0};
            key[r] = row;
        }
        auto it = dictionary.find(key);
        return it == dictionary.end() ? Identity{-1, 0} : it->second;
    };

    // Scanning every origin covers all 64 phases. Tile zero also fills the
    // unused map cells, so it cannot independently establish translation.
    std::map<int, int> votes;
    for (int y = 0; y <= 152; ++y) {
        for (int x = 0; x <= 232; ++x) {
            const int id = identify(x, y).id;
            if (id <= 0) continue;
            const int sx = (8 * (id % 30) + 256 - x) % 256;
            const int sy = (8 * (id / 30) + 256 - y) % 256;
            ++votes[sy * 256 + sx];
            ++result.totalVotes;
        }
    }
    int winner = 0;
    for (auto [offset, n] : votes) {
        if (n > result.votes) {
            result.runnerUp = result.votes;
            result.votes = n;
            winner = offset;
        } else {
            result.runnerUp = std::max(result.runnerUp, n);
        }
    }
    // Require four independent matches and a strict majority across all phases.
    if (result.votes < 4 || 2 * result.votes <= result.totalVotes) return result;
    result.valid = true;
    result.scrollX = winner % 256;
    result.scrollY = winner / 256;
    result.gridX = (256 - result.scrollX) % 8;
    result.gridY = (256 - result.scrollY) % 8;
    for (int y = result.gridY; y <= 152; y += 8) {
        for (int x = result.gridX; x <= 232; x += 8) {
            auto found = identify(x, y);
            int tx = ((x + result.scrollX) % 256) / 8;
            int ty = ((y + result.scrollY) % 256) / 8;
            int expected = tx < 30 && ty < 20 ? ty * 30 + tx : 0;
            if (found.id < 0) ++result.unknown;
            else {
                if (found.id != expected) ++result.misplaced;
                if (found.flip) ++result.flipped;
            }
        }
    }
    return result;
}
