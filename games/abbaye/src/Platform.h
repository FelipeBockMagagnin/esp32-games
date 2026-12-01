// What Sdl.c needs from the machine it runs on: the board (main.cpp) or the PC (tools/shot.cpp)
#ifndef ABBAYE_PLATFORM_H
#define ABBAYE_PLATFORM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FRAME_W 256
#define FRAME_H 192

enum
{
    BUTTON_UP = 1,
    BUTTON_DOWN = 2,
    BUTTON_LEFT = 4,
    BUTTON_RIGHT = 8,
    BUTTON_OK = 16
};

enum
{
    MENU_RESUME,
    MENU_GRAPHICS,
    MENU_TITLE
};

// Palette indices, 4-byte aligned so a cell's rows can be read a word at a time
extern uint32_t abbaye_frame[FRAME_W * FRAME_H / 4];

// Debounced, as BUTTON_* bits
uint8_t abbaye_buttons(void);
void abbaye_present(void);
// About a millisecond spent keeping the sound going
void abbaye_idle(void);
uint32_t abbaye_micros(void);
void abbaye_sound(uint8_t effect);
// The pause menu, over the last frame; returns MENU_*
int abbaye_menu(void);

#ifdef __cplusplus
}
#endif

#endif // ABBAYE_PLATFORM_H
