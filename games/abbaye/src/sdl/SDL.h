// The part of SDL2 the game calls, drawn into a 256x192 frame of palette indices (Sdl.c)
#ifndef ABBAYE_SDL_H
#define ABBAYE_SDL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The game names its files from here; IMG_Load() keeps only the name
#define DATADIR ""

typedef struct
{
    int x, y, w, h;
} SDL_Rect;

typedef struct SDL_Window SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef int32_t SDL_JoystickID;

typedef struct
{
    void *format;
    SDL_Texture *texture;
} SDL_Surface;

enum
{
    SDL_FALSE = 0,
    SDL_TRUE = 1
};

enum
{
    SDL_KEYDOWN = 0x300,
    SDL_KEYUP,
    SDL_CONTROLLERAXISMOTION = 0x650,
    SDL_CONTROLLERBUTTONDOWN,
    SDL_CONTROLLERBUTTONUP,
    SDL_CONTROLLERDEVICEADDED,
    SDL_CONTROLLERDEVICEREMOVED,
    SDL_WINDOWEVENT = 0x200,
    SDL_QUIT = 0x100
};

enum
{
    SDLK_SPACE = ' ',
    SDLK_c = 'c',
    SDLK_f = 'f',
    SDLK_i = 'i',
    SDLK_ESCAPE = 27,
    SDLK_RIGHT = 0x4000004F,
    SDLK_LEFT,
    SDLK_DOWN,
    SDLK_UP
};

enum
{
    SDL_CONTROLLER_BUTTON_A,
    SDL_CONTROLLER_BUTTON_B,
    SDL_CONTROLLER_BUTTON_X,
    SDL_CONTROLLER_BUTTON_Y,
    SDL_CONTROLLER_BUTTON_BACK,
    SDL_CONTROLLER_BUTTON_GUIDE,
    SDL_CONTROLLER_BUTTON_START,
    SDL_CONTROLLER_BUTTON_DPAD_UP = 11,
    SDL_CONTROLLER_BUTTON_DPAD_DOWN,
    SDL_CONTROLLER_BUTTON_DPAD_LEFT,
    SDL_CONTROLLER_BUTTON_DPAD_RIGHT
};

enum
{
    SDL_CONTROLLER_AXIS_LEFTX,
    SDL_CONTROLLER_AXIS_LEFTY
};

#define SDL_WINDOW_FULLSCREEN_DESKTOP 0x1001

typedef struct
{
    uint32_t type;
    struct
    {
        struct
        {
            int32_t sym;
        } keysym;
    } key;
    struct
    {
        uint8_t button;
    } cbutton;
    struct
    {
        uint8_t axis;
        int16_t value;
    } caxis;
    struct
    {
        SDL_JoystickID which;
    } cdevice;
} SDL_Event;

int SDL_PollEvent(SDL_Event *event);
void SDL_Delay(uint32_t ms);

int SDL_RenderClear(SDL_Renderer *renderer);
int SDL_RenderCopy(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *src, const SDL_Rect *dst);
int SDL_RenderCopyEx(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *src, const SDL_Rect *dst,
                     double angle, const void *center, int flip);
void SDL_DestroyTexture(SDL_Texture *texture);

SDL_Texture *SDL_CreateTextureFromSurface(SDL_Renderer *renderer, SDL_Surface *surface);
void SDL_FreeSurface(SDL_Surface *surface);
int SDL_SetColorKey(SDL_Surface *surface, int flag, uint32_t key);
uint32_t SDL_MapRGB(const void *format, uint8_t r, uint8_t g, uint8_t b);

#define SDL_SetWindowFullscreen(window, flags) ((void)(window), (void)(flags), 0)

#ifdef __cplusplus
}
#endif

#endif // ABBAYE_SDL_H
