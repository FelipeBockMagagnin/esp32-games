#ifndef TITLE_SCREEN_H
#define TITLE_SCREEN_H

#include "Screen.h"
#include "Text.h"
#include "Header.h"
#include "ListRow.h"
#include "Settings.h"
#include "../core/ScreenManager.h"
#include "../core/SoundManager.h"
#include "../grid/Board.h"
#include "../grid/Records.h"

// The first screen: the name on tiles that slide in one after another, Play (picking up the
// board's run if there is one), the board, the theme, each board's bests and the controls. The
// logo is drawn on a sprite strip, so the sliding tiles never flicker.
class TitleScreen : public Screen
{
public:
    // `settingsChanged` applies and stores the settings after the theme changes
    TitleScreen(TFT_eSPI &tft, Records &records, void (*save)(), Settings &settings, void (*settingsChanged)(),
                ScreenManager &screenManager, SoundManager &sound, Screen &playScreen);

    void onEnter(TFT_eSPI &tft) override;
    void onExit() override;
    void update(unsigned long now) override;

    void onUpPress() override;
    void onDownPress() override;
    void onConfirmPress() override;

private:
    static const uint8_t ROW_COUNT = 3;
    static const uint8_t LETTER_COUNT = 5;

    TFT_eSPI &tft;
    Records &records;
    void (*save)();
    Settings &settings;
    void (*settingsChanged)();
    ScreenManager &screenManager;
    SoundManager &sound;
    Screen &playScreen;

    Header header;
    ListRow rows[ROW_COUNT]; // Play, mode, theme
    Text bestTitle;
    Text bestNames[MODE_COUNT];
    Text bestValues[MODE_COUNT];
    Text bestTiles[MODE_COUNT];
    Text bestPlays[MODE_COUNT];
    Text controlLines[2];

    TFT_eSprite logo;
    bool logoReady = false;
    uint16_t logoFrame = 0;
    unsigned long lastLogo = 0;

    uint8_t selected = 0;

    void refresh();
    void paint(TFT_eSPI &display);
    // False once every letter has landed
    bool drawLogo();
};

#endif // TITLE_SCREEN_H
