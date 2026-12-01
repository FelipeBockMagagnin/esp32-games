#include <stdlib.h>
#include <string.h>
#include "SDL.h"
#include "SDL_image.h"
#include "SDL_mixer.h"
#include "Assets.h"
#include "Platform.h"
#include "main.h"

uint32_t abbaye_frame[FRAME_W * FRAME_H / 4];
SDL_Renderer *renderer;

struct SDL_Texture
{
    const AbbayeImage *image;
    uint8_t key;
};

SDL_Texture *abbaye_texture(const char *name)
{
    for (const AbbayeImage *image = ABBAYE_IMAGES; image->name != NULL; image++)
    {
        if (strcmp(image->name, name) == 0)
        {
            SDL_Texture *texture = (SDL_Texture *)malloc(sizeof(SDL_Texture));
            texture->image = image;
            texture->key = ABBAYE_TRANSPARENT;
            return texture;
        }
    }
    return NULL;
}

SDL_Surface *IMG_Load(const char *path)
{
    const char *slash = strrchr(path, '/');
    char name[24];
    strncpy(name, slash ? slash + 1 : path, sizeof(name) - 1);
    name[sizeof(name) - 1] = 0;
    char *dot = strchr(name, '.');
    if (dot)
    {
        *dot = 0;
    }
    SDL_Surface *surface = (SDL_Surface *)malloc(sizeof(SDL_Surface));
    surface->format = NULL;
    surface->texture = abbaye_texture(name);
    return surface;
}

uint32_t SDL_MapRGB(const void *format, uint8_t r, uint8_t g, uint8_t b)
{
    return (uint32_t)(r >> 3) << 11 | (uint32_t)(g >> 2) << 5 | b >> 3;
}

int SDL_SetColorKey(SDL_Surface *surface, int flag, uint32_t key)
{
    uint8_t index = ABBAYE_TRANSPARENT;
    for (int i = 0; flag && i < ABBAYE_TRANSPARENT; i++)
    {
        if (ABBAYE_PALETTE[i] == key)
        {
            index = (uint8_t)i;
            break;
        }
    }
    surface->texture->key = index;
    return 0;
}

SDL_Texture *SDL_CreateTextureFromSurface(SDL_Renderer *r, SDL_Surface *surface)
{
    return surface->texture;
}

void SDL_FreeSurface(SDL_Surface *surface)
{
    free(surface);
}

void SDL_DestroyTexture(SDL_Texture *texture)
{
    free(texture);
}

int SDL_RenderClear(SDL_Renderer *r)
{
    memset(abbaye_frame, ABBAYE_BLACK, sizeof(abbaye_frame));
    return 0;
}

static const uint8_t *imageRow(const AbbayeImage *image, int y)
{
    static uint8_t row[FRAME_W];
    if (image->rows == NULL)
    {
        return image->pixels + y * image->w;
    }
    const uint8_t *run = image->pixels + image->rows[y];
    for (int x = 0; x < image->w;)
    {
        memset(row + x, run[1], run[0]);
        x += run[0];
        run += 2;
    }
    return row;
}

// Nearest-neighbour, as SDL scales: only Jean sinking out of the bottom of a room asks for it
int SDL_RenderCopyEx(SDL_Renderer *r, SDL_Texture *texture, const SDL_Rect *srcRect, const SDL_Rect *dstRect,
                     double angle, const void *center, int flip)
{
    if (texture == NULL)
    {
        return -1;
    }
    const AbbayeImage *image = texture->image;
    SDL_Rect src = srcRect ? *srcRect : (SDL_Rect){0, 0, image->w, image->h};
    SDL_Rect dst = dstRect ? *dstRect : (SDL_Rect){0, 0, FRAME_W, FRAME_H};
    if (src.w <= 0 || src.h <= 0 || dst.w <= 0 || dst.h <= 0 || src.x < 0 || src.y < 0 ||
        src.x + src.w > image->w || src.y + src.h > image->h)
    {
        return -1;
    }
    uint8_t *frame = (uint8_t *)abbaye_frame;
    for (int dy = 0; dy < dst.h; dy++)
    {
        int y = dst.y + dy;
        if (y < 0 || y >= FRAME_H)
        {
            continue;
        }
        const uint8_t *row = imageRow(image, src.y + dy * src.h / dst.h) + src.x;
        uint8_t *out = frame + y * FRAME_W;
        for (int dx = 0; dx < dst.w; dx++)
        {
            int x = dst.x + dx;
            if (x < 0 || x >= FRAME_W)
            {
                continue;
            }
            int sx = (flip ? dst.w - 1 - dx : dx) * src.w / dst.w;
            uint8_t p = row[sx];
            if (p != ABBAYE_TRANSPARENT && p != texture->key)
            {
                out[x] = p;
            }
        }
    }
    return 0;
}

int SDL_RenderCopy(SDL_Renderer *r, SDL_Texture *texture, const SDL_Rect *src, const SDL_Rect *dst)
{
    return SDL_RenderCopyEx(r, texture, src, dst, 0, NULL, 0);
}

void SDL_Delay(uint32_t ms)
{
    uint32_t start = abbaye_micros();
    while (abbaye_micros() - start < ms * 1000)
    {
        abbaye_idle();
    }
}

// The game counts its time in frames of a 60 Hz screen
void renderpresent(SDL_Renderer *r)
{
    static uint32_t due = 0;
    static uint8_t third = 0;
    abbaye_present();
    if ((int32_t)(abbaye_micros() - due) > 50000)
    {
        due = abbaye_micros();
    }
    while ((int32_t)(due - abbaye_micros()) > 0)
    {
        abbaye_idle();
    }
    due += 16666 + (++third % 3 == 0);
}

void update_title(SDL_Window *screen, const char *title)
{
}

void gamepad_init(void)
{
}

void gamepad_remove(SDL_JoystickID id)
{
}

int Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops)
{
    abbaye_sound(chunk->effect);
    return 0;
}

static SDL_Event queue[16];
static uint8_t queued = 0;
static uint8_t taken = 0;
static uint8_t reported = 0;
// Held when the menu closed: kept from the game until let go
static uint8_t swallowed = 0;

static void push(uint32_t type, int32_t sym, uint8_t button)
{
    if (queued < sizeof(queue) / sizeof(queue[0]))
    {
        SDL_Event *e = &queue[queued++];
        memset(e, 0, sizeof(*e));
        e->type = type;
        e->key.keysym.sym = sym;
        e->cbutton.button = button;
    }
}

static void key(int32_t sym, int down)
{
    push(down ? SDL_KEYDOWN : SDL_KEYUP, sym, 0);
}

static void pad(uint8_t button, int down)
{
    push(down ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP, 0, button);
}

// OK is the pad's A: jump in the game, start on the title, next on a parchment. Down is also the
// pad's X, which only the title reads, for the instructions. Up opens the menu, which hands the
// game the pad's Y (change graphics) or Back (quit).
static void readButtons(void)
{
    uint8_t now = abbaye_buttons();
    swallowed &= now;
    if (now & ~reported & BUTTON_UP)
    {
        int choice = abbaye_menu();
        uint8_t after = abbaye_buttons();
        uint8_t dropped = reported & ~after;
        if (dropped & BUTTON_DOWN)
        {
            key(SDLK_DOWN, 0);
        }
        if (dropped & BUTTON_LEFT)
        {
            key(SDLK_LEFT, 0);
        }
        if (dropped & BUTTON_RIGHT)
        {
            key(SDLK_RIGHT, 0);
        }
        if (dropped & BUTTON_OK)
        {
            pad(SDL_CONTROLLER_BUTTON_A, 0);
        }
        swallowed = after & ~reported;
        reported = (reported & after) | (after & BUTTON_UP);
        if (choice == MENU_GRAPHICS)
        {
            pad(SDL_CONTROLLER_BUTTON_Y, 1);
        }
        else if (choice == MENU_TITLE)
        {
            pad(SDL_CONTROLLER_BUTTON_BACK, 1);
        }
        return;
    }
    now &= ~swallowed;
    uint8_t changed = now ^ reported;
    reported = now;
    if (changed & BUTTON_DOWN)
    {
        key(SDLK_DOWN, now & BUTTON_DOWN);
        if (now & BUTTON_DOWN)
        {
            pad(SDL_CONTROLLER_BUTTON_X, 1);
        }
    }
    if (changed & BUTTON_LEFT)
    {
        key(SDLK_LEFT, now & BUTTON_LEFT);
    }
    if (changed & BUTTON_RIGHT)
    {
        key(SDLK_RIGHT, now & BUTTON_RIGHT);
    }
    if (changed & BUTTON_OK)
    {
        pad(SDL_CONTROLLER_BUTTON_A, now & BUTTON_OK);
    }
}

int SDL_PollEvent(SDL_Event *event)
{
    if (taken == queued)
    {
        taken = queued = 0;
        readButtons();
    }
    if (taken == queued)
    {
        abbaye_idle();
        return 0;
    }
    *event = queue[taken++];
    return 1;
}
