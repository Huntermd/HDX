// HDX.h : Include file for standard system include files,
// or project specific include files.

#pragma once

#include <iostream>
#include "HDXCore.h"

constexpr uint32_t VRAMBASE = 0x06000000;
constexpr uint32_t PALETTEBASE = 0x05000000;



struct ScanLine {
    int y = 0;
    int scrollX[4] = { 0 };
    int scrollY[4] = { 0 };
    int bgPriority[4] = { 0 };
    uint16_t BGxCNT[4] = { 0 };

    // Engine-relative base for BG VRAM (0x06000000 for A, 0x06200000 for B).
    // The renderer adds char/screen base offsets to this and reads through
    // ppuReadVram so banking is honoured.
    uint32_t vramBase;

    uint8_t* palette;
   // PPU* ppu;             // back-pointer for VRAM lookups
};

struct Pixel2 {
    uint16_t preColor;
    uint8_t prioritN;
    bool transparent;
    bool isObj;
};


Pixel2 oneTilePixel(int y, int x, ScanLine* s, int bg);
uint32_t finalColor(uint16_t color);

// TODO: Reference additional headers your program requires here.
