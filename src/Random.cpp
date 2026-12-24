#include "HDXCore.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <random>
#include <vector>

namespace {
int pick(int low, int high) {
    static thread_local std::mt19937 rng(std::random_device{}());
    return std::uniform_int_distribution<int>(low, high)(rng);
}

void write16(uint8_t* dst, int value) {
    dst[0] = value & 255;
    dst[1] = value >> 8;
}

bool saveReference(int width, int height, const std::vector<uint8_t>& rgb) {
    for (unsigned i = 1; ; ++i) {
        char name[32];
        std::snprintf(name, sizeof name, "random_%03u.png", i);
        FILE* file = std::fopen(name, "wbx");
        if (!file) {
            if (errno == EEXIST) continue;
            return false;
        }
        auto write = [](void* stream, void* bytes, int size) {
            std::fwrite(bytes, 1, size, static_cast<FILE*>(stream));
        };
        bool ok = stbi_write_png_to_func(write, file, width, height, 3, rgb.data(), width * 3)
                  && !std::ferror(file);
        if (std::fclose(file) == 0 && ok) return true;
        std::remove(name);
        return false;
    }
}
}

bool GBASystem::random() {
    const bool bitmap = pick(0, 1);
    return random(pick(1, bitmap ? 240 : 512), pick(1, bitmap ? 160 : 512), bitmap);
}

bool GBASystem::random(int width, int height, bool isBitmap) {
    if (width < 1 || height < 1 || width > (isBitmap ? 240 : 512)
        || height > (isBitmap ? 160 : 512)) return false;

    GBAOutput out{};
    std::vector<uint8_t> rgb(width * height * 3);
    auto pixel = [&](int x, int y, int color) {
        for (int c = 0; c < 3; ++c) {
            int v = (color >> (5 * c)) & 31;
            rgb[(y * width + x) * 3 + c] = (v << 3) | (v >> 2);
        }
    };

    if (isBitmap) {
        write16(out.registers, 3 | (1 << 10)); // Mode 3, BG2
        out.registers[0x21] = out.registers[0x27] = 1;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int color = pick(0, 0x7fff);
                write16(out.vram + 2 * (240 * y + x), color);
                pixel(x, y, color);
            }
        }
    } else {
        const int blocksWide = width > 256 ? 2 : 1;
        const int size = (width > 256) | ((height > 256) << 1);
        write16(out.registers, 1 << 8); // Mode 0, BG0
        write16(out.registers + 8, (size << 14) | (SCREEN_BASE_BLOCK << 8)
                | (1 << 7) | (CHAR_BASE_BLOCK << 2));

        uint16_t palette[256]{};
        for (int i = 1; i < 256; ++i) {
            palette[i] = pick(0, 0x7fff);
            write16(out.paletteRam + 2 * i, palette[i]);
        }
        // Reserve tile zero for blank map entries. Reuse tiles before reaching the map.
        constexpr int capacity = (TILEMAP_OFFSET - TILESET_OFFSET) / TILE_SIZE - 1;
        const int count = std::min(capacity, ((width + 7) / 8) * ((height + 7) / 8));
        auto tiles = out.vram + TILESET_OFFSET;
        for (int i = TILE_SIZE; i < (count + 1) * TILE_SIZE; ++i)
            tiles[i] = pick(1, 255);

        for (int ty = 0; ty * 8 < height; ++ty) {
            for (int tx = 0; tx * 8 < width; ++tx) {
                int tile = pick(1, count);
                int block = (ty / 32) * blocksWide + tx / 32;
                int entry = block * 1024 + (ty % 32) * 32 + tx % 32;
                write16(out.vram + TILEMAP_OFFSET + entry * 2, tile);
                for (int y = 0; y < 8 && ty * 8 + y < height; ++y)
                    for (int x = 0; x < 8 && tx * 8 + x < width; ++x)
                        pixel(tx * 8 + x, ty * 8 + y, palette[tiles[tile * TILE_SIZE + y * 8 + x]]);
            }
        }
    }
    if (!saveReference(width, height, rgb)) return false;
    data = out;
    randomOutput = true;
    mode = isBitmap ? 3 : 0;
    return true;
}
