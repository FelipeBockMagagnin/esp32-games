// Runs the game on the PC with the firmware's settings: picks a map in the menu, waits out the
// countdown, plays the moves given, and writes the last frame doubled to 320x240 as on the board.
//   shot <out.png> <map> [key:frames]...   keys: up down left right a b wait; maps count from 0
// Fails if the race never starts or the game exits.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "../src/LicarConfig.h"
#include "Png.h"

static const int W = LCR_SETTING_RESOLUTION_X;
static const int H = LCR_SETTING_RESOLUTION_Y;
static uint16_t screen[W * H];
static uint8_t keys[LCR_KEYS_TOTAL];
static uint32_t now = 0;

void LCR_drawPixel(unsigned long index, uint16_t color) { screen[index] = color; }
void LCR_sleep(uint16_t) {}
uint8_t LCR_keyPressed(uint8_t key) { return key < LCR_KEYS_TOTAL ? keys[key] : 0; }
void LCR_log(const char *s) { fprintf(stderr, "%s\n", s); }
char LCR_getNextDataFileChar(void) { return 0; }
void LCR_appendDataStr(const char *) {}
void licarSound(uint8_t) {}

static bool step()
{
    now += 1000 / LCR_SETTING_FPS;
    return LCR_gameStep(now);
}

static bool tap(int key)
{
    memset(keys, 0, sizeof(keys));
    keys[key] = 1;
    bool alive = step();
    keys[key] = 0;
    return alive && step();
}

static int keyIndex(const std::string &name)
{
    const char *names[] = {"up", "right", "down", "left", "a", "b"};
    for (int i = 0; i < LCR_KEYS_TOTAL; i++)
    {
        if (name == names[i])
        {
            return i;
        }
    }
    return -1;
}

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "usage: shot <out.png> <map> [key:frames]...\n");
        return 2;
    }
    if (!licarAllocate())
    {
        fprintf(stderr, "out of memory\n");
        return 1;
    }
    LCR_gameInit(0, nullptr);
    bool alive = step() && tap(LCR_KEY_RIGHT);
    for (int i = atoi(argv[2]); alive && i > 0; i--)
    {
        alive = tap(LCR_KEY_DOWN);
    }
    alive = alive && tap(LCR_KEY_A);
    int frames = 0;
    while (alive && LCR_game.state != LCR_GAME_STATE_RUN)
    {
        if (++frames > 600)
        {
            fprintf(stderr, "the race never started (state %d)\n", LCR_game.state);
            return 1;
        }
        alive = step();
    }
    for (int i = 3; alive && i < argc; i++)
    {
        std::string arg = argv[i];
        size_t colon = arg.find(':');
        std::string name = arg.substr(0, colon);
        int count = colon == std::string::npos ? 1 : atoi(arg.c_str() + colon + 1);
        memset(keys, 0, sizeof(keys));
        if (name != "wait")
        {
            int k = keyIndex(name);
            if (k < 0)
            {
                fprintf(stderr, "unknown key %s\n", name.c_str());
                return 2;
            }
            keys[k] = 1;
        }
        for (int f = 0; alive && f < count; f++)
        {
            alive = step();
        }
    }
    if (!alive)
    {
        fprintf(stderr, "the game exited\n");
        return 1;
    }

    static uint16_t out[W * 2 * H * 2];
    for (int y = 0; y < H * 2; y++)
    {
        for (int x = 0; x < W * 2; x++)
        {
            out[y * W * 2 + x] = screen[y / 2 * W + x / 2];
        }
    }
    writePng(argv[1], out, W * 2, H * 2);
    printf("map %s, state %d, %d km/h, run %u ms\n", (*licarMap).name, LCR_game.state, (int)LCR_carSpeedKMH(),
           (unsigned)(LCR_game.runTime * LCR_RACING_TICK_MS));
    return 0;
}
