// The game's settings, shared by the firmware and the PC tools, then the game itself
#ifndef LICAR_CONFIG_H
#define LICAR_CONFIG_H

#include <stdint.h>
#include <stdlib.h>

#define LCR_SETTING_RESOLUTION_X 160
#define LCR_SETTING_RESOLUTION_Y 120
#define LCR_SETTING_FPS 30
#define LCR_SETTING_MUSIC 0
#define LCR_SETTING_SKY_SIZE 1
#define LCR_SETTING_TEXTURE_SUBSAMPLE 4
#define LCR_SETTING_PARTICLES 0
#define LCR_SETTING_CAR_ANIMATION_SUBDIVIDE 0
#define S3L_PERSPECTIVE_CORRECTION 0

// LC4 is the biggest map: 2347 blocks, 3914 vertices, 7070 triangles
#define LCR_SETTING_MAP_MAX_BLOCKS 2600
#define LCR_SETTING_MAX_MAP_VERTICES 4000
#define LCR_SETTING_MAX_MAP_TRIANGLES 7200

#define LCR_SETTING_REPLAY_MAX_SIZE 256
#define LCR_SETTING_GHOST_MAX_SAMPLES 128

#ifndef LCR_SETTING_LOG_LEVEL
#define LCR_SETTING_LOG_LEVEL 0
#endif

void licarSound(uint8_t sound);
#define LCR_PLAY_SOUND_CALLBACK(s) licarSound(s);

// Static DRAM ends at about 124 KB on this core (Bluetooth reserves the rest), and the
// z-buffer, the map's mesh and its blocks alone take 190 KB, more than any one heap region. Each of the game's three big
// variables becomes a pointer to the same type, which licarAllocate() fills from the heap: the
// game's own `LCR_renderer.x` reads `(*licarRenderer).x`, and its headers stay unchanged.
#define S3L_zBuffer (*licarZBuffer)
#define LCR_renderer (*licarRenderer)
#define LCR_currentMap (*licarMap)

#include "licar/game.h"

#undef S3L_zBuffer
#undef LCR_renderer
#undef LCR_currentMap

#ifdef ARDUINO
#include <esp_heap_caps.h>
#else
#define MALLOC_CAP_8BIT 0
#define MALLOC_CAP_32BIT 0
#define heap_caps_malloc(size, caps) malloc(size)
#endif

// Zeroed a word at a time: a MALLOC_CAP_32BIT block may be IRAM, which faults on byte stores
inline void *licarZeroed(size_t size, uint32_t caps)
{
    size_t words = (size + 3) / 4;
    uint32_t *block = (uint32_t *)heap_caps_malloc(words * 4, caps);
    for (size_t i = 0; block != nullptr && i < words; i++)
    {
        block[i] = 0;
    }
    return block;
}

// Biggest first, so each lands in a heap region that still has room for it. The z-buffer is
// only ever read and written as whole words, so it may take IRAM if DRAM is short.
inline bool licarAllocate()
{
    licarRenderer = (decltype(licarRenderer))licarZeroed(sizeof(*licarRenderer), MALLOC_CAP_8BIT);
    licarZBuffer = (decltype(licarZBuffer))licarZeroed(sizeof(*licarZBuffer), MALLOC_CAP_32BIT);
    licarMap = (decltype(licarMap))licarZeroed(sizeof(*licarMap), MALLOC_CAP_8BIT);
    return licarRenderer != nullptr && licarZBuffer != nullptr && licarMap != nullptr;
}

#endif // LICAR_CONFIG_H
