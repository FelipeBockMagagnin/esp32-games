// Runs the real screens on the PC through scripted scenes and saves what the panel would show
// as a PNG per scene, a small bot doing the sliding. Build and run with tools/shots.sh [out_dir].
#include <string>
#include "Png.h"
#include "../src/core/ScreenManager.h"
#include "../src/core/SoundManager.h"
#include "../src/screens/ConfirmScreen.h"
#include "../src/screens/PlayScreen.h"
#include "../src/screens/SettingsScreen.h"
#include "../src/screens/TitleScreen.h"
#include "../src/grid/Board.h"
#include "../src/grid/Records.h"
#include "../src/ui/Themes.h"

long random(long max) { return max > 0 ? rand() % max : 0; }
long random(long min, long max) { return min + random(max - min); }

static uint32_t state = 0xC0FFEEu;
static uint32_t source()
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static TFT_eSPI tft;
static Records records;
static Board board;
static Settings settings = {0, 1, 0};
static SoundManager sound(0);
static ScreenManager screens(tft);
static void nothing() {}
static void applyTheme()
{
    Theme::setActive(settings.theme);
    settings.theme = Theme::getActive();
}
static ConfirmScreen resetScreen({"Reset", "Reset everything?", "Every best, run and setting", "will be erased.",
                                  "Resetting..."},
                                 Theme::BAD, nothing, screens, sound);
static PlayScreen playScreen(tft, board, records, source, nothing, screens, sound);
static TitleScreen titleScreen(tft, records, nothing, settings, applyTheme, screens, sound, playScreen);
static SettingsScreen settingsScreen(settings, nothing, nothing, screens, sound, resetScreen);

static std::string outDir = ".";

static void run(unsigned long ms)
{
    for (unsigned long t = 0; t < ms; t += 16)
    {
        stubNow += 16;
        screens.update(stubNow);
    }
}

static void shot(const std::string &name)
{
    writePng(outDir + "/" + name + ".png", tft.pixels.data(), TFT_WIDTH, TFT_HEIGHT);
}

static void press(Dir dir)
{
    switch (dir)
    {
    case Dir::UP:
        screens.handleUpPress();
        break;
    case Dir::DOWN:
        screens.handleDownPress();
        break;
    case Dir::LEFT:
        screens.handleBackPress();
        break;
    case Dir::RIGHT:
        screens.handleRightPress();
        break;
    }
}

// Keeps the big tiles in the bottom-left corner, as a patient player would
static void playMoves(uint32_t count)
{
    static const Dir ORDER[] = {Dir::DOWN, Dir::LEFT, Dir::RIGHT, Dir::UP};
    for (uint32_t i = 0; i < count && board.canMove(); i++)
    {
        for (Dir d : ORDER)
        {
            Board probe = board;
            if (probe.slide(d, source))
            {
                press(d);
                break;
            }
        }
        run(16);
    }
    run(300);
}

// Lays tiles on the open board, keeping its score; `goal` says the goal was reached already
static void fill(const uint8_t *exps, bool goal = true)
{
    uint8_t n = board.size();
    uint8_t cells[MAX_CELLS] = {};
    for (uint8_t y = 0; y < n; y++)
    {
        for (uint8_t x = 0; x < n; x++)
        {
            cells[y * MAX_SIZE + x] = exps[y * n + x];
        }
    }
    board.restore(board.mode(), cells, board.score(), board.moves(), goal);
}

static void openGame(Mode mode)
{
    records.mode = (uint8_t)mode;
    screens.setScreen(0);
    screens.handleConfirmPress();
    run(50);
}

static void quit()
{
    screens.handleConfirmPress();
    screens.handleDownPress();
    screens.handleDownPress();
    screens.handleConfirmPress();
    run(100);
}

// Every tile from 2 to 4096 on a 4x4, with one pair about to merge
static const uint8_t SHOWCASE[] = {1, 2, 3, 4, 8, 7, 6, 5, 9, 10, 11, 12, 1, 1, 0, 2};

int main(int argc, char **argv)
{
    if (argc > 1)
    {
        outDir = argv[1];
    }
    defaultRecords(records);
    records.best[0] = 1876;
    records.bestTile[0] = 8;
    records.plays[0] = 6;
    records.best[1] = 21530;
    records.bestTile[1] = 11;
    records.plays[1] = 31;
    records.best[2] = 58212;
    records.bestTile[2] = 12;
    records.plays[2] = 4;
    stubNow = 1000;
    screens.addScreen(&titleScreen, "Dobra");
    screens.addScreen(&settingsScreen, "Settings");
    run(100);
    shot("01_title_sliding");
    run(1000);
    shot("02_title");

    screens.handleConfirmPress();
    run(100);
    shot("03_start");
    playMoves(40);
    shot("04_playing");
    screens.handleBackPress();
    run(48);
    shot("05_sliding");
    run(400);

    fill(SHOWCASE);
    screens.handleConfirmPress();
    screens.handleConfirmPress();
    run(50);
    shot("06_showcase");
    screens.handleBackPress();
    run(16 * 8);
    shot("07_merge_pop");
    run(400);
    screens.handleConfirmPress();
    run(50);
    shot("08_paused");
    screens.handleDownPress();
    screens.handleDownPress();
    screens.handleConfirmPress();
    run(200);
    shot("09_title_resume");

    openGame(Mode::SMALL);
    static const uint8_t NEAR_GOAL[] = {7, 7, 3, 2, 1, 4, 1, 2, 0};
    fill(NEAR_GOAL, false);
    screens.handleConfirmPress();
    screens.handleConfirmPress();
    run(50);
    screens.handleBackPress();
    run(600);
    shot("10_goal");
    run(600);
    screens.handleConfirmPress();
    run(100);
    shot("11_keep_going");
    playMoves(100000);
    run(1200);
    shot("12_no_moves");
    screens.handleDownPress();
    screens.handleConfirmPress();
    run(200);

    openGame(Mode::BIG);
    playMoves(400);
    shot("13_big");
    quit();
    run(200);
    shot("14_title_after");

    screens.setScreen(1);
    run(200);
    shot("15_settings");
    screens.handleUpPress();
    screens.handleConfirmPress();
    run(200);
    shot("16_reset");
    screens.handleBackPress();
    run(200);

    for (uint8_t t = 0; t < THEME_COUNT; t++)
    {
        settings.theme = t;
        applyTheme();
        screens.setScreen(1);
        screens.setScreen(0);
        run(1200);
        std::string name = std::string(THEMES[t].name);
        shot("17_title_" + name);
        openGame(Mode::CLASSIC);
        fill(SHOWCASE);
        screens.handleConfirmPress();
        screens.handleConfirmPress();
        run(50);
        shot("18_play_" + name);
        quit();
    }
    return 0;
}
