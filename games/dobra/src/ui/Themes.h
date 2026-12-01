#ifndef UI_THEMES_H
#define UI_THEMES_H

#include "Theme.h"

// How a theme draws a tile
enum class TileStyle : uint8_t
{
    SOFT, // A rounded key with a darker lip below
    GLOW, // A lit outline and number on the empty cell's colour
    INK,  // Paper with an inked border, the number in the same ink
    LCD   // A square in a square, square corners
};

struct ThemeDef
{
    const char *name; // Title value, 9 chars max
    TileStyle style;
    uint16_t colors[COLOR_SLOT_COUNT]; // RGB565, in ColorSlot order
};

static constexpr uint16_t rgb(uint32_t hex)
{
    return (uint16_t)(((hex >> 19) & 0x1F) << 11 | ((hex >> 10) & 0x3F) << 5 | ((hex >> 3) & 0x1F));
}

// Every theme keeps CONFIRM at the physical button's red. The tiles run from cool to warm and
// out past it, so that no two neighbours share a hue.
static constexpr ThemeDef THEMES[] = {
    {"Dusk", TileStyle::SOFT,
     {rgb(0x0c0c1c), rgb(0x121226), rgb(0x1c1c38), rgb(0x2a2a52), rgb(0x26264a), rgb(0x5a5aa0),
      rgb(0xe8e8ff), rgb(0xa8a8d8), rgb(0x60609a), rgb(0x8ab4ff), rgb(0xffd070), rgb(0x7ae0a0), rgb(0xff7a7a),
      rgb(0xe06048), rgb(0x4a2a2a), rgb(0x8ab4ff), rgb(0x1c1c38), rgb(0x5a5aa0),
      rgb(0x1c1c38), rgb(0x26264a),
      rgb(0x3c4c82), rgb(0x3f6cb0), rgb(0x2f90bc), rgb(0x22aa9c), rgb(0x4cc06c), rgb(0x9ccc3c),
      rgb(0xe8c43a), rgb(0xf09a3a), rgb(0xe8644a), rgb(0xd8407a), rgb(0xa848c8), rgb(0xf4f0ff),
      rgb(0x141428), rgb(0xf4f4ff)}},
    {"Mint", TileStyle::SOFT,
     {rgb(0xb8e0d0), rgb(0xe4f4ec), rgb(0xf2faf6), rgb(0xc8ecdc), rgb(0xb0d8c8), rgb(0x2a8a70),
      rgb(0x123a30), rgb(0x2a6a58), rgb(0x7aa89a), rgb(0xd0406a), rgb(0x9a6a00), rgb(0x1a8a4a), rgb(0xc02a3a),
      rgb(0xe06048), rgb(0xf0c0b0), rgb(0x2a8a70), rgb(0xf2faf6), rgb(0x2a8a70),
      rgb(0x9ccfba), rgb(0xbfe3d4),
      rgb(0xffffff), rgb(0xeaf8cc), rgb(0xbce894), rgb(0x80d49c), rgb(0x44c0a8), rgb(0x2aa0c0),
      rgb(0x3a78d0), rgb(0x5a52c8), rgb(0x7a3ab0), rgb(0x9a2a8a), rgb(0x1e2a5a), rgb(0x0a1020),
      rgb(0x123a30), rgb(0xffffff)}},
    {"Neon", TileStyle::GLOW,
     {rgb(0x07060f), rgb(0x0b0a18), rgb(0x15132a), rgb(0x2a2050), rgb(0x2a2448), rgb(0x7a4cff),
      rgb(0xf0eaff), rgb(0xb8a8ff), rgb(0x6a5a9a), rgb(0xff3ad0), rgb(0xffe060), rgb(0x40ffb0), rgb(0xff4a6a),
      rgb(0xe06048), rgb(0x4a2030), rgb(0xff3ad0), rgb(0x15132a), rgb(0x7a4cff),
      rgb(0x100e20), rgb(0x05040c),
      rgb(0x40d8ff), rgb(0x40ffb0), rgb(0x9aff40), rgb(0xffe060), rgb(0xff9a40), rgb(0xff4a6a),
      rgb(0xff3ad0), rgb(0xb070ff), rgb(0x7a7aff), rgb(0x40a0ff), rgb(0xffffff), rgb(0xffd700),
      rgb(0x05040c), rgb(0xffffff)}},
    {"Paper", TileStyle::INK,
     {rgb(0xece6d4), rgb(0xf6f1e2), rgb(0xefe9d6), rgb(0xe4dcc4), rgb(0xd4ccb4), rgb(0x3a4a7a),
      rgb(0x1e2a4a), rgb(0x3a4a7a), rgb(0x8a8a9a), rgb(0xc03030), rgb(0x8a6a10), rgb(0x2a6a3a), rgb(0xc03030),
      rgb(0xe06048), rgb(0xf0c8b8), rgb(0x3a4a7a), rgb(0xefe9d6), rgb(0x3a4a7a),
      rgb(0xd8e0ec), rgb(0xeae8e0),
      rgb(0x5a6a8a), rgb(0x2a7a8a), rgb(0x2a7a3a), rgb(0x6a7a1a), rgb(0x8a6a10), rgb(0xa04a1a),
      rgb(0xc03030), rgb(0xa02a6a), rgb(0x7a2a9a), rgb(0x4a2ab0), rgb(0x1e2a4a), rgb(0x000000),
      rgb(0x1e2a4a), rgb(0xfbf8ee)}},
    {"Pocket", TileStyle::LCD,
     {rgb(0x8a9a6a), rgb(0xa4b484), rgb(0x98a878), rgb(0x8a9a6a), rgb(0x8a9a6a), rgb(0x2a3a1e),
      rgb(0x1a2612), rgb(0x34462a), rgb(0x6a7a54), rgb(0x1a2612), rgb(0x2a3a1e), rgb(0x2a3a1e), rgb(0x1a2612),
      rgb(0xe06048), rgb(0xc0a080), rgb(0x2a3a1e), rgb(0x98a878), rgb(0x2a3a1e),
      rgb(0x8e9e6e), rgb(0x98a878),
      rgb(0xd0e0ac), rgb(0xbccc98), rgb(0x5e6e48), rgb(0x52623e), rgb(0x465634), rgb(0x3a4a2c),
      rgb(0x2e3e22), rgb(0x26361c), rgb(0x1e2c16), rgb(0x1a2612), rgb(0x121c0c), rgb(0x0a1206),
      rgb(0x1a2612), rgb(0xd8e4b8)}},
};
static constexpr uint8_t THEME_COUNT = sizeof(THEMES) / sizeof(THEMES[0]);

inline const ThemeDef &activeTheme()
{
    return THEMES[Theme::getActive()];
}

#endif // UI_THEMES_H
