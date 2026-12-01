// Runs the game on the PC through the same SDL stand-in as the board: plays the buttons given, one
// frame each of a 60 Hz screen, and writes the last frame as the board shows it (320x240).
//   shot <out.png> [key:frames]...   keys: up down left right ok wait
// Fails unless the game itself is on screen at the end.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "Png.h"
#include "../src/Assets.h"
#include "../src/Scale.h"

extern "C" {
#include "startscreen.h"
#include "history.h"
#include "game.h"
#include "gameover.h"
#include "ending.h"
uint (*abbaye_stagedata)[22][32];
int (*abbaye_enemydata)[7][15];
}

struct Step
{
    uint8_t buttons;
    int frames;
};

static std::vector<Step> script;
static uint32_t now = 0;
static uint8_t state = 0;
static const char *out;
static const uint32_t FRAME_US = 16667;

static void finish();

// The step under way at the time now, or the script's end
static size_t current()
{
    uint32_t t = now / FRAME_US;
    for (size_t i = 0; i < script.size(); i++)
    {
        if (t < (uint32_t)script[i].frames)
        {
            return i;
        }
        t -= script[i].frames;
    }
    finish();
    return script.size();
}

static void finish()
{
    std::vector<uint16_t> picture(OUT_W * OUT_H);
    std::vector<uint16_t> cells(OUT_W * OUT_CELL);
    for (int cy = 0; cy < FRAME_H / CELL; cy++)
    {
        scaleCells(ABBAYE_PALETTE, 0, FRAME_W / CELL, cy, cells.data());
        std::copy(cells.begin(), cells.end(), picture.begin() + cy * OUT_CELL * OUT_W);
    }
    writePng(out, picture.data(), OUT_W, OUT_H);
    if (state != 2)
    {
        fprintf(stderr, "the game is not on screen (state %d)\n", state);
        exit(1);
    }
    exit(0);
}

extern "C" uint8_t abbaye_buttons(void)
{
    return script[current()].buttons;
}

extern "C" void abbaye_present(void)
{
    current();
}

extern "C" void abbaye_idle(void)
{
    now += 1000;
    current();
}

extern "C" uint32_t abbaye_micros(void)
{
    return now;
}

extern "C" void abbaye_sound(uint8_t) {}

extern "C" int abbaye_menu(void)
{
    return MENU_RESUME;
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: shot <out.png> [key:frames]...\n");
        return 2;
    }
    out = argv[1];
    const char *names[] = {"up", "down", "left", "right", "ok"};
    for (int i = 2; i < argc; i++)
    {
        std::string arg = argv[i];
        size_t colon = arg.find(':');
        std::string name = arg.substr(0, colon);
        Step step = {0, colon == std::string::npos ? 1 : atoi(arg.c_str() + colon + 1)};
        for (int k = 0; k < 5; k++)
        {
            if (name == names[k])
            {
                step.buttons = 1 << k;
            }
        }
        if (step.buttons == 0 && name != "wait")
        {
            fprintf(stderr, "unknown key %s\n", name.c_str());
            return 2;
        }
        script.push_back(step);
    }
    abbaye_stagedata = (uint(*)[22][32])malloc(sizeof(uint) * 25 * 22 * 32);
    abbaye_enemydata = (int(*)[7][15])malloc(sizeof(int) * 25 * 7 * 15);
    uint8_t grapset = 0, fullscreen = 0;
    for (;;)
    {
        switch (state)
        {
        case 0:
            startscreen(nullptr, &state, &grapset, &fullscreen);
            break;
        case 1:
            history(nullptr, &state, &grapset, &fullscreen);
            break;
        case 2:
            game(nullptr, &state, &grapset, &fullscreen);
            break;
        case 3:
            gameover(nullptr, &state);
            break;
        case 4:
            ending(nullptr, &state);
            break;
        default:
            state = 0;
        }
    }
}
