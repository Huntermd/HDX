#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <filesystem>
#include <iostream>
#include <string>
#include <iomanip>
#include "HDX.h"

uint8_t* vram;
uint8_t* paletteRam;



int main() {

    /*
    Temporary gba example,
    loads img
    returns gba data
    runs through the ppu process
    outputs results to the data folder
    */

    
    uint32_t frameBuffer[240 * 160] = {};
    ScanLine s;

    //vram = new uint8_t[96 * 1024]();
    //paletteRam = new uint8_t[1024]();
   
    Scene scene;
    scene.loadSpriteLayer(DATA_DIR "/characters.png", ROLE::SPRITE, true, 0, 0);
    GBAOutput output = scene.gbaData();

    Layer spriteLayer = scene.exportLayer(0, ROLE::SPRITE);

    int height = spriteLayer.map.height;
    int width = spriteLayer.map.width;

    int spriteWidth = 16;
    int spriteHeight = 16;

    spriteLayer.split(spriteWidth, spriteHeight);

    tilePositon* sprites = spriteLayer.exportTileMap();

    if (!sprites)
        return 1;

    int spriteCount = spriteLayer.getSpriteCount();

    int tileWidth = spriteWidth / 8;
    int tileHeight = spriteHeight / 8;
    int tilesPerSprite = tileWidth * tileHeight;

    for (int sp = 0; sp < spriteCount; sp++) {

        unsigned char* buffer =
            new unsigned char[spriteWidth * spriteHeight * 4] {};

        tilePositon* sprite = &sprites[sp * tilesPerSprite];

        for (int ty = 0; ty < tileHeight; ty++) {
            for (int tx = 0; tx < tileWidth; tx++) {

                tilePositon pos = sprite[ty * tileWidth + tx];

                for (const auto& tile : spriteLayer.map.tileset.tiles) {

                    if (tile.tileId != pos.tileNumber)
                        continue;

                    for (int y = 0; y < 8; y++) {
                        for (int x = 0; x < 8; x++) {

                            int px = pos.hflip ? 7 - x : x;
                            int py = pos.vflip ? 7 - y : y;

                            int paletteIndex = tile.pixelsI[py * 8 + px];

                            auto& color = spriteLayer.map.palette[paletteIndex];

                            int index = ((ty * 8 + y) * spriteWidth
                                + (tx * 8 + x)) * 4;

                            buffer[index] = color.pixel.R;
                            buffer[index + 1] = color.pixel.G;
                            buffer[index + 2] = color.pixel.B;
                            buffer[index + 3] = color.pixel.A;
                        }
                    }

                    break;
                }
            }
        }

        std::string imgPATH = DATA_DIR "/Sprite";
        imgPATH += std::to_string(sp);
        imgPATH += ".png";

        stbi_write_png(
            imgPATH.c_str(),
            spriteWidth,
            spriteHeight,
            4,
            buffer,
            spriteWidth * 4
        );

        delete[] buffer;
    }

    delete[] sprites;

    return 0;
    memcpy(vram, output.vram, sizeof(output.vram));
    memcpy(paletteRam, output.paletteRam, sizeof(output.paletteRam));
    

    s.vramBase = VRAMBASE;
    s.palette = paletteRam;
    s.BGxCNT[0] = (output.registers[0x09]<<8)| output.registers[0x08];
    
        for (int y = 0; y < 160; y++) {
            s.y = y;
           
            int bufferPos = (y) * 240;
            for (int x = 0; x < 240; x++)
            {
                Pixel2 pixel = oneTilePixel(y, x, &s, 0);
                frameBuffer[bufferPos + x] = finalColor(pixel.preColor);
            }
        }
        
        uint8_t rgb[240 * 160 * 3] = {};

        for (int i = 0; i < 240 * 160; i++) {
            rgb[i * 3] = (frameBuffer[i] >> 16) & 0xFF;
            rgb[i * 3 + 1] = (frameBuffer[i] >> 8) & 0xFF;
            rgb[i * 3 + 2] = frameBuffer[i] & 0xFF;
        }
        
        stbi_write_png(
            DATA_DIR "/output2.png",
            240,
            160,
            3,
            rgb,
            240 * 3
        );
        
        delete[] vram;
        delete[] paletteRam;

        

    return 0;
}


Pixel2 oneTilePixel(int y, int x, ScanLine* s, int bg) {
    // Decode BGxCNT for char/screen base offsets.
    uint16_t bgcnt = s->BGxCNT[bg];

    uint8_t bgPriority = bgcnt & 3;
    uint32_t charBase = ((bgcnt >> 2) & 0x3) * 0x4000;
    uint32_t scrnBase = ((bgcnt >> 8) & 0x1F) * 0x800;
    bool is256 = (bgcnt >> 7) & 1;

    int scrollX = 0;
    int scrollY = 0;

    int bgx = (x + scrollX) & 0xFF;
    int bgy = (y + scrollY) & 0xFF;

    int tileX = bgx >> 3;
    int tileY = bgy >> 3;

    int mapIndex = tileY * 32 + tileX;

    // Read map entry.
    uint32_t mapAddr = s->vramBase + scrnBase + mapIndex * 2;
    uint16_t entry = (vram[(mapAddr+1)- VRAMBASE] <<8) | vram[mapAddr-VRAMBASE];

    int tileIndex = entry & 0x3FF;
    int hflip = (entry >> 10) & 1;
    int vflip = (entry >> 11) & 1;
    int paletteN = (entry >> 12) & 0xF;

    int row = bgy & 7;
    int column = bgx & 7;

    if (hflip) column = 7 - column;
    if (vflip) row = 7 - row;

    // Tile base address.
    uint32_t tileAddr;

    if (is256) {
        // 8bpp tile = 64 bytes
        tileAddr = s->vramBase + charBase + tileIndex * 64;
    }
    else {
        // 4bpp tile = 32 bytes
        tileAddr = s->vramBase + charBase + tileIndex * 32;
    }

    uint8_t colorIx;

    if (is256) {
        // 8bpp:
        // 8 bytes per row, 1 byte per pixel
        uint32_t pixelAddr = tileAddr + row * 8 + column;

        colorIx = vram[pixelAddr - VRAMBASE];
    }
    else {
        // 4bpp:
        // 4 bytes per row, 2 pixels per byte
        uint32_t byteAddr = tileAddr + row * 4 + (column >> 1);

        uint8_t byte = vram[byteAddr - VRAMBASE];

        if (column & 1) {
            // odd pixel = high nibble
            colorIx = byte >> 4;
        }
        else {
            // even pixel = low nibble
            colorIx = byte & 0xF;
        }
    }

    // Palette index 0 = transparent for text BGs.
    if (colorIx == 0) {
        uint16_t backdrop =
            s->palette[0] |
            ((uint16_t)s->palette[1] << 8);

        return Pixel2{ backdrop, 4, true, false };
    }

    int palOffset;

    if (is256) {
        palOffset = colorIx * 2;
    }
    else {
        palOffset = (paletteN * 16 + colorIx) * 2;
    }

    uint16_t lo = s->palette[palOffset];
    uint16_t hi = s->palette[palOffset + 1];

    uint16_t finalColor = lo | (hi << 8);

    return Pixel2{ finalColor, bgPriority, false, false };
}


uint32_t finalColor(uint16_t color) {
    uint32_t r5 = (color >> 0) & 0x1F;
    uint32_t g5 = (color >> 5) & 0x1F;
    uint32_t b5 = (color >> 10) & 0x1F;

    uint32_t r = (r5 << 3) | (r5 >> 2);
    uint32_t g = (g5 << 3) | (g5 >> 2);
    uint32_t b = (b5 << 3) | (b5 >> 2);

    return (0xFFu << 24) | (r << 16) | (g << 8) | b;
}





