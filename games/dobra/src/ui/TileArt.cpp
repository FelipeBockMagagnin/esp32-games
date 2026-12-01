#include "TileArt.h"
#include <stdio.h>
#include <string.h>
#include "Themes.h"

struct Glyph
{
    char c;
    uint8_t rows[5]; // Bit 2 is the leftmost column
};

static const Glyph GLYPHS[] = {
    {'0', {0b111, 0b101, 0b101, 0b101, 0b111}}, {'1', {0b010, 0b110, 0b010, 0b010, 0b111}},
    {'2', {0b111, 0b001, 0b111, 0b100, 0b111}}, {'3', {0b111, 0b001, 0b011, 0b001, 0b111}},
    {'4', {0b101, 0b101, 0b111, 0b001, 0b001}}, {'5', {0b111, 0b100, 0b111, 0b001, 0b111}},
    {'6', {0b111, 0b100, 0b111, 0b101, 0b111}}, {'7', {0b111, 0b001, 0b001, 0b010, 0b010}},
    {'8', {0b111, 0b101, 0b111, 0b101, 0b111}}, {'9', {0b111, 0b101, 0b111, 0b001, 0b111}},
    {'A', {0b010, 0b101, 0b111, 0b101, 0b101}}, {'B', {0b110, 0b101, 0b110, 0b101, 0b110}},
    {'D', {0b110, 0b101, 0b101, 0b101, 0b110}}, {'O', {0b111, 0b101, 0b101, 0b101, 0b111}},
    {'R', {0b110, 0b101, 0b110, 0b101, 0b101}}, {'+', {0b000, 0b010, 0b111, 0b010, 0b000}},
};

static const Glyph *find(char c)
{
    for (const Glyph &g : GLYPHS)
    {
        if (g.c == c)
        {
            return &g;
        }
    }
    return nullptr;
}

static uint16_t mix(uint16_t a, uint16_t b, uint8_t amount)
{
    uint8_t ra = a >> 11, ga = (a >> 5) & 63, ba = a & 31;
    uint8_t rb = b >> 11, gb = (b >> 5) & 63, bb = b & 31;
    uint8_t r = ra + ((rb - ra) * amount) / 255;
    uint8_t g = ga + ((gb - ga) * amount) / 255;
    uint8_t bl = ba + ((bb - ba) * amount) / 255;
    return (uint16_t)(r << 11 | g << 5 | bl);
}

static bool light(uint16_t c)
{
    uint16_t r = (c >> 11) * 255 / 31, g = ((c >> 5) & 63) * 255 / 63, b = (c & 31) * 255 / 31;
    return r * 299 + g * 587 + b * 114 > 155000;
}

namespace TileArt
{
    int16_t radius(int16_t size)
    {
        return activeTheme().style == TileStyle::LCD ? 0 : size / 8;
    }

    uint8_t fitScale(uint8_t length, int16_t size)
    {
        int16_t byHeight = size * 9 / 20 / 5;
        int16_t byWidth = (size - 6) / (4 * length - 1);
        int16_t scale = byHeight < byWidth ? byHeight : byWidth;
        return scale < 1 ? 1 : (uint8_t)scale;
    }

    void glyphs(TFT_eSPI &gfx, int16_t cx, int16_t cy, const char *text, uint8_t scale, uint16_t color)
    {
        int16_t length = (int16_t)strlen(text);
        int16_t x = cx - (4 * length - 1) * scale / 2;
        int16_t y = cy - 5 * scale / 2;
        for (const char *p = text; *p; p++, x += 4 * scale)
        {
            const Glyph *g = find(*p);
            if (g == nullptr)
            {
                continue;
            }
            for (uint8_t row = 0; row < 5; row++)
            {
                for (uint8_t col = 0; col < 3; col++)
                {
                    if (g->rows[row] & (4 >> col))
                    {
                        gfx.fillRect(x + col * scale, y + row * scale, scale, scale, color);
                    }
                }
            }
        }
    }

    void cell(TFT_eSPI &gfx, int16_t x, int16_t y, int16_t size)
    {
        int16_t r = radius(size);
        if (r > 0)
        {
            gfx.fillRoundRect(x, y, size, size, r, Theme::CELL);
        }
        else
        {
            gfx.fillRect(x, y, size, size, Theme::CELL);
        }
    }

    void tile(TFT_eSPI &gfx, int16_t x, int16_t y, int16_t size, uint8_t exp, const char *label)
    {
        if (exp == 0)
        {
            cell(gfx, x, y, size);
            return;
        }
        uint16_t color = Theme::tile(exp);
        uint16_t cellColor = Theme::CELL;
        uint16_t ink;
        int16_t r = radius(size);
        int16_t lift = 0;
        switch (activeTheme().style)
        {
        case TileStyle::SOFT:
        {
            lift = size >= 24 ? size / 18 + 1 : 1;
            gfx.fillRoundRect(x, y, size, size, r, mix(color, 0, 90));
            gfx.fillRoundRect(x, y, size, size - lift, r, color);
            ink = light(color) ? (uint16_t)Theme::INK_DARK : (uint16_t)Theme::INK_LIGHT;
            break;
        }
        case TileStyle::GLOW:
            gfx.fillRoundRect(x, y, size, size, r, mix(cellColor, color, exp >= 7 ? 70 : 30));
            gfx.drawRoundRect(x, y, size, size, r, color);
            gfx.drawRoundRect(x + 1, y + 1, size - 2, size - 2, r > 0 ? r - 1 : 0, color);
            ink = color;
            break;
        case TileStyle::INK:
            // From 2048 up the tile is inked solid, the number left in paper
            if (exp >= 11)
            {
                gfx.fillRoundRect(x, y, size, size, r, color);
                ink = Theme::INK_LIGHT;
                break;
            }
            gfx.fillRoundRect(x, y, size, size, r, Theme::INK_LIGHT);
            gfx.drawRoundRect(x, y, size, size, r, color);
            gfx.drawRoundRect(x + 1, y + 1, size - 2, size - 2, r > 0 ? r - 1 : 0, color);
            ink = color;
            break;
        default:
            gfx.fillRect(x, y, size, size, color);
            ink = light(color) ? (uint16_t)Theme::INK_DARK : (uint16_t)Theme::INK_LIGHT;
            gfx.drawRect(x + 2, y + 2, size - 4, size - 4, ink);
            break;
        }

        char number[24];
        if (label == nullptr)
        {
            snprintf(number, sizeof(number), "%lu", 1UL << exp);
            label = number;
        }
        uint8_t scale = fitScale((uint8_t)strlen(label), size);
        glyphs(gfx, x + size / 2, y + (size - lift) / 2, label, scale, ink);
    }
}
