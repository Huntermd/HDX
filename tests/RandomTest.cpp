#include "HDXCore.h"
#include <filesystem>
#include <stdexcept>

static void check(bool ok) {
    if (!ok) throw std::runtime_error("Random image test failed");
}

static int read16(const uint8_t* p) {
    return p[0] | (p[1] << 8);
}

static void verify(GBASystem& gba, const char* path, int width, int height, bool bitmap) {
    const Scene& scene = gba.getScene();
    check(gba.validateScene());
    check(scene.getLayerCount(ROLE::BITMAP) == int(bitmap));
    check(scene.getLayerCount(ROLE::BGHDA) == int(!bitmap));
    check(read16(gba.getData().registers) == (bitmap ? 0x403 : 0x100));
    gba.generateData();
    const auto& out = gba.getData();
    int w, h, channels;
    auto pixels = stbi_load(path, &w, &h, &channels, 3);
    check(pixels && w == width && h == height);
    check(read16(out.registers) == (bitmap ? 0x403 : 0x100));
    int control = read16(out.registers + 8);
    if (!bitmap) check(control == (0x1c80 | (w > 256 ? 0x4000 : 0) | (h > 256 ? 0x8000 : 0)));
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int color;
            if (bitmap) {
                color = read16(out.vram + 2 * (240 * y + x));
            } else {
                int block = (x >> 8) + (y >> 8) * (w > 256 ? 2 : 1);
                int index = ((y & 255) / 8) * 32 + (x & 255) / 8;
                int tile = read16(out.vram + 0xe000 + block * 2048 + index * 2);
                check(tile < 896);
                int entry = out.vram[tile * 64 + (y % 8) * 8 + x % 8];
                color = read16(out.paletteRam + entry * 2);
            }
            for (int c = 0; c < 3; ++c) {
                int v = (color >> (5 * c)) & 31;
                check(pixels[(y * w + x) * 3 + c] == ((v << 3) | (v >> 2)));
            }
        }
    }
    stbi_image_free(pixels);
}

int main() {
    namespace fs = std::filesystem;
    auto original = fs::current_path();
    auto dir = original / "hdx-random-test";
    check(fs::create_directory(dir));
    fs::current_path(dir);
    GBASystem gba;
    check(!gba.random(0, 8) && !gba.random(513, 1) && !gba.random(1, 161, true));
    check(gba.random(1, 1));
    verify(gba, "random_001.png", 1, 1, false);
    check(gba.random(240, 160, true));
    verify(gba, "random_002.png", 240, 160, true);
    check(gba.random(512, 512));
    verify(gba, "random_003.png", 512, 512, false);
    check(gba.random(13, 259));
    verify(gba, "random_004.png", 13, 259, false);
    check(gba.random(37, 19, true));
    verify(gba, "random_005.png", 37, 19, true);
    check(gba.random());
    int w, h, channels;
    check(stbi_info("random_006.png", &w, &h, &channels));
    bool bitmap = (gba.getData().registers[0] & 7) == 3;
    check(w <= (bitmap ? 240 : 512) && h <= (bitmap ? 160 : 512));
    verify(gba, "random_006.png", w, h, bitmap);
    Scene scene;
    check(scene.random(17, 21));
    auto layer = scene.getLayer(0, ROLE::BGHDA);
    check(layer && layer->map.width == 24 && layer->map.height == 24);
    check(scene.random(19, 23, true));
    auto image = scene.getBitmap(0);
    check(image && image->exportPixels() && image->getPixelCount() == 19 * 23);
    check(!scene.getLayer(0, ROLE::BGHDA));
    check(!scene.random(-1, 1) && scene.getBitmap(0) == image);
    check(scene.random());
    fs::current_path(original);
    fs::remove_all(dir);
}
