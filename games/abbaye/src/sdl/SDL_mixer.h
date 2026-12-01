// Effects become pitch sweeps on the buzzer (main.cpp); the music has no buzzer version
#ifndef ABBAYE_SDL_MIXER_H
#define ABBAYE_SDL_MIXER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint8_t effect;
} Mix_Chunk;

typedef struct
{
    uint8_t unused;
} Mix_Music;

int Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops);

#define Mix_PlayMusic(music, loops) ((void)(music), (void)(loops), 0)
#define Mix_HaltMusic() 0
#define Mix_PauseMusic()
#define Mix_ResumeMusic()
#define Mix_FreeMusic(music) ((void)(music))
#define Mix_FreeChunk(chunk) ((void)(chunk))

#ifdef __cplusplus
}
#endif

#endif // ABBAYE_SDL_MIXER_H
