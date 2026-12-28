#pragma once

// Rows are ATTR0 shape, columns are ATTR1 size.
inline constexpr int objDimensions[3][4][2] = {
        {{8,8}, {16,16}, {32,32}, {64,64}},
        {{16,8}, {32,8}, {32,16}, {64,32}},
        {{8,16}, {8,32}, {16,32}, {32,64}}
    };

inline int spriteFormat(int width, int height) {
    for (int shape = 0; shape < 3; ++shape)
        for (int size = 0; size < 4; ++size)
            if (objDimensions[shape][size][0] == width && objDimensions[shape][size][1] == height)
                return shape * 4 + size;
    return -1;
}
