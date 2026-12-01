// The game's 256x192 drawn at 5/4 to fill the panel's 320x240: each 8x8 cell becomes 10x10, its
// first and fifth rows and columns doubled
#ifndef ABBAYE_SCALE_H
#define ABBAYE_SCALE_H

#include <stdint.h>
#include "Platform.h"

static const int OUT_W = FRAME_W * 5 / 4;
static const int OUT_H = FRAME_H * 5 / 4;
static const int CELL = 8;
static const int OUT_CELL = 10;
static const uint8_t CELL_SOURCE[OUT_CELL] = {0, 0, 1, 2, 3, 4, 4, 5, 6, 7};

// Cells [cx, cx + n) of cell row cy, as RGB565 from `palette`, n * 10 wide and 10 tall
inline void scaleCells(const uint16_t *palette, int cx, int n, int cy, uint16_t *out)
{
    const uint8_t *frame = (const uint8_t *)abbaye_frame;
    int w = n * OUT_CELL;
    for (int oy = 0; oy < OUT_CELL; oy++)
    {
        const uint8_t *src = frame + (cy * CELL + CELL_SOURCE[oy]) * FRAME_W + cx * CELL;
        uint16_t *line = out + oy * w;
        if (oy > 0 && CELL_SOURCE[oy] == CELL_SOURCE[oy - 1])
        {
            for (int x = 0; x < w; x++)
            {
                line[x] = line[x - w];
            }
            continue;
        }
        for (int c = 0; c < n; c++, src += CELL, line += OUT_CELL)
        {
            for (int ox = 0; ox < OUT_CELL; ox++)
            {
                line[ox] = palette[src[CELL_SOURCE[ox]]];
            }
        }
    }
}

#endif // ABBAYE_SCALE_H
