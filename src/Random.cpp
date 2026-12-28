#include "SpriteFormat.h"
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

Pixel randomColor() {
    auto channel = []() {
        int v = pick(0, 31);
        return static_cast<uint8_t>((v << 3) | (v >> 2));
    };
    return {channel(), channel(), channel()};
}

bool saveReference(int width, int height, const Pixel* pixels, int stride, const char* prefix = "random") {
    for (unsigned i = 1; ; ++i) {
        char name[32];
        std::snprintf(name, sizeof name, "%s_%03u.png", prefix, i);
        FILE* file = std::fopen(name, "wbx");
        if (!file) {
            if (errno == EEXIST) continue;
            return false;
        }
        auto write = [](void* stream, void* bytes, int size) {
            std::fwrite(bytes, 1, size, static_cast<FILE*>(stream));
        };
        bool ok = stbi_write_png_to_func(write, file, width, height, 4, pixels, stride * sizeof(Pixel))
                  && !std::ferror(file);
        if (std::fclose(file) == 0 && ok) return true;
        std::remove(name);
        return false;
    }
}
}

bool Scene::random() {
    const bool bitmap = pick(0, 1);
    return random(pick(1, bitmap ? 240 : 512), pick(1, bitmap ? 160 : 512), bitmap);
}

bool Scene::random(int width, int height, bool isBitmap) {
    if (width < 1 || height < 1 || width > (isBitmap ? 240 : 512)
        || height > (isBitmap ? 160 : 512)) return false;

    // Pad only the tile storage. The reference PNG keeps the requested dimensions.
    int stride = isBitmap ? width : (width + 7) & ~7;
    int rows = isBitmap ? height : (height + 7) & ~7;
    std::vector<Pixel> pixels(stride * rows);
    Scene next;
    if (isBitmap) {
        for (auto& pixel : pixels) pixel = randomColor();
        next.bitmaps[0].loadPixels(pixels.data(), width, height);
    } else {
        Centroid palette[256]{};
        for (int i = 1; i < 256; ++i) palette[i].pixel = randomColor();

        // Repeat random 8x8 patches so even a 512x512 image fits below the tilemap.
        constexpr int capacity = (TILEMAP_OFFSET - TILESET_OFFSET) / TILE_SIZE;
        int count = std::min(capacity, stride * rows / 64);
        std::vector<Pixel> patches(count * 64);
        for (auto& pixel : patches) pixel = palette[pick(1, 255)].pixel;
        for (int y = 0; y < rows; y += 8) {
            for (int x = 0; x < stride; x += 8) {
                auto patch = patches.data() + 64 * pick(0, count - 1);
                for (int row = 0; row < 8; ++row)
                    std::copy_n(patch + row * 8, 8, pixels.data() + (y + row) * stride + x);
            }
        }
        next.bgLayers[0].loadPixels(pixels.data(), stride, rows, palette);
        if (config.sharedPalette) {
            next.globalBGPalette = new Centroid[256];
            std::copy_n(palette, 256, next.globalBGPalette);
        }
    }
    if (!saveReference(width, height, pixels.data(), stride)) return false;

    // Commit only after a successful export. next releases the previous scene.
    replaceLayers(next);
    return true;
}

void Scene::replaceLayers(Scene& next) {
    std::swap(bgLayers, next.bgLayers);
    std::swap(spriteLayers, next.spriteLayers);
    std::swap(bitmaps, next.bitmaps);
    std::swap(globalBGPalette, next.globalBGPalette);
    std::swap(globalSpritePalette, next.globalSpritePalette);
}

void Layer::loadPixels(const Pixel* pixels, int width, int height, const Centroid* palette) {
    // Generated colors already belong to the palette, so no quantization is needed.
    uint8_t indices[32768]{};
    for (int i = 1; i < 256; ++i) indices[bgr(palette[i].pixel)] = i;
    std::vector<int> indexed(width * height);
    for (int i = 0; i < width * height; ++i) indexed[i] = pixels[i].A ? indices[bgr(pixels[i])] : 0;
    auto replacement = createTileMap(indexed.data(), "random", width, height, 4,
                                     palette, config.indivisualTileFlip);
    delete[] map.positions;
    delete[] map.palette;
    map = std::move(replacement);
    sourcePath.clear();
    role = ROLE::BGHDA;
    priority = postion = 0;
    isSplit = false;
    is8bpp = paletteLoaded = isActive = true;
}

void Bitmap::loadPixels(const Pixel* source, int w, int h) {
    auto copy = new Pixel[w * h];
    std::copy_n(source, w * h, copy);
    delete[] pixels;
    pixels = copy;
    width = w;
    height = h;
    isActive = true;
}

bool GBASystem::random() {
    if (!scene.random()) return false;
    generateData();
    return true;
}

bool GBASystem::random(int width, int height, bool isBitmap) {
    if (!scene.random(width, height, isBitmap)) return false;
    generateData();
    return true;
}

bool Scene::randomSprite(int index) {
    const auto& size = objDimensions[pick(0, 2)][pick(0, 3)];
    return randomSprite(size[0], size[1], index);
}

bool Scene::randomSprite(int width, int height, int index) {
    if (index < 0 || index >= spriteCapacity() || spriteFormat(width, height) < 0)
        return false;

    // All active objects must fit in the same OAM and OBJ tile region.
    int objects = 1;
    int bytes = width * height;
    for (int i = 0; i < spriteCapacity(); ++i) {
        const Layer* other = getLayer(i, ROLE::SPRITE);
        if (!other || i == index) continue;
        objects += other->getSpriteCount();
        bytes += other->map.width * other->map.height;
    }
    if (objects > 128 || bytes > (getLayerCount(ROLE::BITMAP) ? 16384 : 32768))
        return false;

    Centroid colors[256]{};
    if (config.sharedPalette && globalSpritePalette) {
        std::copy_n(globalSpritePalette, 256, colors);
    } else {
        colors[0].pixel = {0, 0, 0, 0};
        for (int i = 1; i < 256; ++i) colors[i].pixel = randomColor();
    }

    std::vector<Pixel> pixels(width * height);
    for (auto& pixel : pixels) {
        pixel = colors[pick(1, 255)].pixel;
        pixel.A = pick(0, 3) ? 255 : 0;
    }
    // Include both transparent and opaque samples even in the smallest sprite.
    pixels.front().A = 0;
    pixels.back().A = 255;
    if (!saveReference(width, height, pixels.data(), width, "random_sprite")) return false;

    auto& layer = spriteLayers[index];
    layer.updateLayerConfig({true, false, true});
    layer.loadPixels(pixels.data(), width, height, colors);
    layer.role = ROLE::SPRITE;
    layer.postion = index;
    if (config.sharedPalette && !globalSpritePalette) {
        globalSpritePalette = new Centroid[256];
        std::copy_n(colors, 256, globalSpritePalette);
    }
    return true;
}

bool GBASystem::randomSprite(int index) {
    if (!scene.randomSprite(index)) return false;
    generateData();
    return (data.registers[1] & 0x10) != 0;
}

bool GBASystem::randomSprite(int width, int height, int index) {
    if (!scene.randomSprite(width, height, index)) return false;
    generateData();
    return (data.registers[1] & 0x10) != 0;
}
