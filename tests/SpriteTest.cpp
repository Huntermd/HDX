#include "HDXCore.h"
#include <filesystem>
#include <stdexcept>
#include <vector>

static void check(bool value) {
    if (!value) throw std::runtime_error("Sprite output mismatch");
}

int main() {
    namespace fs = std::filesystem;
    const auto dir = fs::current_path() / "hdx-sprite-test";
    check(fs::create_directory(dir));
    const auto path = (dir / "sheet.png").string();
    std::vector<Pixel> pixels(32 * 16);
    for (int i = 0; i < 512; ++i)
        pixels[i] = {255, 0, 0, static_cast<uint8_t>((i % 32 < 8 || i / 32 >= 8) ? 0 : 255)};
    check(stbi_write_png(path.c_str(), 32, 16, 4, pixels.data(), 128));
    GBASystem gba;
    check(!gba.generateSpriteData());
    check(gba.loadSprite(path, 2));
    check(gba.splitSprite(2, 16, 8));
    check(gba.generateSpriteData());
    const auto& out = gba.getData();
    check(out.registers[0] == 64 && out.registers[1] == 16);
    for (int n = 0; n < 4; ++n) {
        auto a = out.oam + 8 * n;
        check(a[0] == 0 && a[1] == 0x60 && a[2] == 0 && a[3] == 0);
        check(a[4] == n * 4 && a[5] == 0);
    }
    check(out.oam[33] == 2 && out.oam[1017] == 2);
    for (int i = 0; i < 512; ++i) {
        int index = out.vram[0x10000 + i];
        check((index != 0) == (i >= 64 && i < 256));
        if (index) check(out.paletteRam[512 + index * 2] == 31);
    }
    check(gba.loadSprite(path, 5));
    check(gba.splitSprite(5, 8, 16));
    gba.generateData();
    check(out.oam[33] == 0xa0 && out.oam[36] == 16);
    auto original = fs::current_path();
    fs::current_path(dir);
    check(gba.random(240, 160, true));
    auto first = out.vram[0];
    check(gba.loadSprite(path, 0));
    gba.generateData();
    check(out.registers[0] == 67 && out.registers[1] == 20 && out.vram[0] == first);
    check(out.oam[5] == 2 && out.oam[3] == 128 && out.vram[0x14000 + 64]);
    pixels.resize(256 * 128);
    check(stbi_write_png(path.c_str(), 256, 128, 4, pixels.data(), 1024));
    check(gba.loadSprite(path, 0) && gba.splitSprite(0, 64, 64));
    check(!gba.generateSpriteData()); // Exceeds bitmap OBJ VRAM.
    check(gba.random(32, 32));
    check(gba.loadSprite(path, 0) && gba.splitSprite(0, 16, 16));
    gba.generateData();
    check(out.registers[1] == 17 && out.oam[1017] == 32);
    check(out.oam[1020] == 248 && out.oam[1021] == 3);
    check(gba.splitSprite(0, 8, 8) && !gba.generateSpriteData()); // Over 128 objects.
    GBASystem generated;
    check(!generated.randomSprite(12, 8));
    check(!generated.randomSprite(8, 8, -1));
    check(generated.randomSprite(32, 16));
    const auto& obj = generated.getData();
    check(obj.oam[0] == 0 && obj.oam[1] == 0x60 && obj.oam[2] == 0 && obj.oam[3] == 128);
    check(obj.oam[4] == 0 && obj.oam[5] == 0);
    int w, h, channels;
    auto png = stbi_load("random_sprite_001.png", &w, &h, &channels, 4);
    check(png && w == 32 && h == 16);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const auto pixel = png + 4 * (y * w + x);
            int tile = (y / 8) * (w / 8) + x / 8;
            int ix = obj.vram[65536 + tile * 64 + y % 8 * 8 + x % 8];
            check((ix == 0) == (pixel[3] == 0));
            int addr = 512 + ix * 2;
            if (ix) check(bgr({pixel[0], pixel[1], pixel[2]}) ==
                          (obj.paletteRam[addr] | (obj.paletteRam[addr + 1] << 8)));
        }
    }
    stbi_image_free(png);
    check(generated.randomSprite(1));
    check(generated.getScene().getLayerCount(ROLE::SPRITE) == 2);
    check(generated.random(32, 32, true));
    auto bg = obj.vram[0];
    check(generated.randomSprite());
    check(obj.vram[0] == bg && obj.oam[5] == 2 && obj.registers[1] == 20);
    check(generated.random(32, 32));
    check(generated.randomSprite(64, 64) && obj.registers[1] == 17);
    Scene scene;
    check(scene.randomSprite() && scene.getLayer(0, ROLE::SPRITE));
    check(scene.randomSprite(8, 32, 2) && scene.getLayer(2, ROLE::SPRITE));
    fs::current_path(original);
    fs::remove_all(dir);
}
