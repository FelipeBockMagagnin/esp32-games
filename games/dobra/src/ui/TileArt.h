#ifndef UI_TILE_ART_H
#define UI_TILE_ART_H

#include <TFT_eSPI.h>

// Draws the board's pieces in the active theme's TileStyle, on the panel or on a sprite. Every
// call paints its whole square except the rounded corners, which stay the board's.
namespace TileArt
{
    int16_t radius(int16_t size);

    void cell(TFT_eSPI &gfx, int16_t x, int16_t y, int16_t size);
    // `exp` 0 is an empty cell; `label` replaces the number
    void tile(TFT_eSPI &gfx, int16_t x, int16_t y, int16_t size, uint8_t exp, const char *label = nullptr);

    // Our own chunky 3x5 font: digits, a few capitals and '+', centred on (cx, cy)
    void glyphs(TFT_eSPI &gfx, int16_t cx, int16_t cy, const char *text, uint8_t scale, uint16_t color);
    // The largest scale at which `length` glyphs fit a tile `size` wide
    uint8_t fitScale(uint8_t length, int16_t size);
}

#endif // UI_TILE_ART_H
