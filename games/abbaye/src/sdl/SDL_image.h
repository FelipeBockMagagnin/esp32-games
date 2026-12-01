#ifndef ABBAYE_SDL_IMAGE_H
#define ABBAYE_SDL_IMAGE_H

#include "SDL.h"

#ifdef __cplusplus
extern "C" {
#endif

// Looks the picture up by the name in `path`, as tools/convert.py stored it
SDL_Surface *IMG_Load(const char *path);

#ifdef __cplusplus
}
#endif

#endif // ABBAYE_SDL_IMAGE_H
