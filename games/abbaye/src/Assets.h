#ifndef ABBAYE_ASSETS_H
#define ABBAYE_ASSETS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Palette index of a pixel that is not drawn
#define ABBAYE_TRANSPARENT 255
#define ABBAYE_BLACK 0

// `rows` null: `pixels` holds w*h palette indices. Otherwise each row starts at pixels + rows[y],
// as (count, index) pairs.
typedef struct
{
    const char *name;
    uint16_t w, h;
    const uint8_t *pixels;
    const uint32_t *rows;
} AbbayeImage;

extern const AbbayeImage ABBAYE_IMAGES[];
extern const uint16_t ABBAYE_PALETTE[256];
extern const uint16_t ABBAYE_STAGE[25 * 22 * 32];
extern const int16_t ABBAYE_ENEMIES[25 * 7 * 15];

#ifdef __cplusplus
}
#endif

#endif // ABBAYE_ASSETS_H
