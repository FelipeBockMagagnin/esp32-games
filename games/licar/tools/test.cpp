// The data file on the PC, written and read by the game itself: beaten maps and replays survive,
// a map keeps only its newest replay, and the file never outgrows what NVS keeps. Build and run
// with tools/test.sh.
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../src/LicarConfig.h"
#include "../src/DataFile.h"

static DataFile file;
static uint8_t keys[LCR_KEYS_TOTAL];
static uint32_t now = 0;
static int saves = 0;

void LCR_drawPixel(unsigned long, uint16_t) {}
void LCR_sleep(uint16_t) {}
uint8_t LCR_keyPressed(uint8_t key) { return keys[key]; }
void LCR_log(const char *) {}
char LCR_getNextDataFileChar(void) { return file.next(); }
void LCR_appendDataStr(const char *str) { saves += file.append(str); }
void licarSound(uint8_t) {}

static void step(int frames)
{
    for (int i = 0; i < frames; i++)
    {
        now += 1000 / LCR_SETTING_FPS;
        LCR_gameStep(now);
    }
}

static void race(unsigned map, int frames)
{
    LCR_gameLoadMap(map);
    LCR_gameSetState(LCR_GAME_STATE_LOADING);
    LCR_game.menu.selectedTab = 1;
    step(120);
    assert(LCR_game.state == LCR_GAME_STATE_RUN);
    keys[LCR_KEY_UP] = 1;
    step(frames);
    keys[LCR_KEY_UP] = 0;
}

static void markBeaten()
{
    _LCR_gameDataCharWrite('#');
    _LCR_gameDataCharWrite('B');
    for (const char *c = (*licarMap).name; *c; c++)
    {
        _LCR_gameDataCharWrite(*c);
    }
    _LCR_gameDataCharWrite(';');
    _LCR_gameDataCharWrite('\n');
}

static void rewound()
{
    while (file.next() != 0)
    {
    }
}

int main()
{
    assert(licarAllocate());
    LCR_gameInit(0, nullptr);
    unsigned maps = LCR_countData('M');
    assert(maps == 10);

    race(5, 40);
    assert(!LCR_mapIsBeaten("LCtiny1"));
    markBeaten();
    assert(saves == 1);
    assert(LCR_mapIsBeaten("LCtiny1"));
    assert(!LCR_mapIsBeaten("LCtiny2"));
    markBeaten();
    assert(LCR_countData('B') == 1);

    LCR_gameSaveReplay();
    assert(saves == 3);
    assert(LCR_countData('R') == 1);
    race(5, 60);
    LCR_gameSaveReplay();
    assert(LCR_countData('R') == 1);
    race(6, 30);
    LCR_gameSaveReplay();
    assert(LCR_countData('R') == 2);
    assert(LCR_countData('M') == maps);

    // The newest replay of each map wins, the beaten maps stay, and the oldest replays go first
    char fake[600];
    for (int i = 0; i < 20; i++)
    {
        int n = snprintf(fake, sizeof(fake), "#Rmap%02d 00'12'345;", i);
        memset(fake + n, 'e', 500);
        strcpy(fake + n + 500, "\n");
        file.append(fake);
        assert(file.size() <= DataFile::KEEP);
    }
    assert(LCR_mapIsBeaten("LCtiny1"));
    assert(LCR_countData('B') == 1);
    assert(LCR_countData('M') == maps);
    assert(strstr(file.bytes(), "map19") != nullptr);
    assert(strstr(file.bytes(), "map00") == nullptr);
    assert(strstr(file.bytes(), "LCtiny2") == nullptr);

    // What NVS gets back loads as it was
    DataFile copy;
    copy.load(file.bytes(), file.size());
    assert(copy.size() == file.size() && memcmp(copy.bytes(), file.bytes(), file.size()) == 0);
    rewound();
    assert(file.next() == '#');

    puts("data file: ok");
    return 0;
}
