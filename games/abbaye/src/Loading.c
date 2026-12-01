// Upstream's loading.c read files from disk; here everything is in flash (Assets.c)
#include <string.h>
#include "loading.h"
#include "Assets.h"

SDL_Texture *abbaye_texture(const char *name);

static const char *const EFFECTS[] = {"shoot", "doorfx", "Item", "jump", "slash", "mechanismn", "onedeathn"};
static Mix_Chunk chunks[sizeof(EFFECTS) / sizeof(EFFECTS[0])];
static Mix_Music music;

void loaddata(uint stagedata[][22][32], int enemydata[][7][15])
{
    for (int i = 0; i < 25 * 22 * 32; i++)
    {
        stagedata[0][0][i] = ABBAYE_STAGE[i];
    }
    for (int i = 0; i < 25 * 7 * 15; i++)
    {
        enemydata[0][0][i] = ABBAYE_ENEMIES[i];
    }
}

void loadingmusic(Mix_Music *bso[], Mix_Chunk *fx[])
{
    for (int i = 0; i < 8; i++)
    {
        bso[i] = &music;
    }
    for (int i = 0; i < 7; i++)
    {
        fx[i] = loadwav(EFFECTS[i]);
    }
}

SDL_Texture *loadtexture(SDL_Renderer *renderer, const char *file)
{
    return abbaye_texture(file);
}

Mix_Music *loadmus(const char *file)
{
    return &music;
}

Mix_Chunk *loadwav(const char *file)
{
    for (uint8_t i = 0; i < sizeof(EFFECTS) / sizeof(EFFECTS[0]); i++)
    {
        if (strcmp(EFFECTS[i], file) == 0)
        {
            chunks[i].effect = i;
            return &chunks[i];
        }
    }
    return &chunks[0];
}
