#include "TitleScreen.h"
#include "../ui/TileArt.h"
#include "../ui/Themes.h"

static const int16_t LOGO_TILE = 36;
static const int16_t LOGO_GAP = 8;
static const int16_t LOGO_Y = 52;
static const int16_t LOGO_X = (240 - 5 * LOGO_TILE - 4 * LOGO_GAP) / 2;

static const int16_t ROW_X = 5;
static const int16_t PLAY_Y = 102;
static const int16_t ROW_PITCH = ListRow::DEFAULT_H + 8;
static const int16_t BEST_Y = 210;
static const int16_t BEST_PITCH = 13;
static const int16_t CONTROLS_Y = 274;

static const unsigned long LOGO_FRAME_MS = 30;
static const uint8_t LETTER_STAGGER = 4;
static const uint16_t REPLAY_FRAMES = 300;

static const char *const LETTERS[] = {"D", "O", "B", "R", "A"};
// Colours from the middle of the tile run, where every theme is at its brightest
static const uint8_t LETTER_EXPS[] = {3, 4, 5, 6, 7};
// How far right of its place a letter is, frame by frame: in fast, a nudge past, back
static const int16_t SLIDE_IN[] = {240, 170, 112, 66, 32, 10, -3, -2, 0};
static const uint8_t SLIDE_FRAMES = sizeof(SLIDE_IN) / sizeof(SLIDE_IN[0]);

TitleScreen::TitleScreen(TFT_eSPI &tft, Records &records, void (*save)(), Settings &settings,
                         void (*settingsChanged)(), ScreenManager &screenManager, SoundManager &sound,
                         Screen &playScreen)
    : tft(tft),
      records(records),
      save(save),
      settings(settings),
      settingsChanged(settingsChanged),
      screenManager(screenManager),
      sound(sound),
      playScreen(playScreen),
      header("Dobra"),
      bestTitle(120, BEST_Y, "BEST SCORE   TOP TILE", Theme::TEXT_2, 1, TC_DATUM),
      logo(&tft)
{
    addElement(&header);
    setHeader(&header);
    static const char *const TITLES[ROW_COUNT] = {"Play", "Board", "Theme"};
    for (uint8_t i = 0; i < ROW_COUNT; i++)
    {
        rows[i].setPosition(ROW_X, PLAY_Y + i * ROW_PITCH);
        rows[i].setTitle(TITLES[i]);
        addElement(&rows[i]);
    }
    addElement(&bestTitle);
    for (uint8_t i = 0; i < MODE_COUNT; i++)
    {
        int16_t y = BEST_Y + 14 + i * BEST_PITCH;
        bestNames[i] = Text(20, y, MODE_NAMES[i], Theme::TEXT_2, 1, TL_DATUM);
        bestValues[i] = Text(112, y, "", Theme::TEXT_2, 1, TR_DATUM);
        bestTiles[i] = Text(164, y, "", Theme::TEXT_2, 1, TR_DATUM);
        bestPlays[i] = Text(222, y, "", Theme::TEXT_2, 1, TR_DATUM);
        addElement(&bestNames[i]);
        addElement(&bestValues[i]);
        addElement(&bestTiles[i]);
        addElement(&bestPlays[i]);
    }
    controlLines[0] = Text(120, CONTROLS_Y, "Arrows slide every tile", Theme::TEXT_DIM, 1, TC_DATUM);
    controlLines[1] = Text(120, CONTROLS_Y + 12, "Equal tiles join, OK pauses", Theme::TEXT_DIM, 1, TC_DATUM);
    addElement(&controlLines[0]);
    addElement(&controlLines[1]);
}

void TitleScreen::refresh()
{
    for (uint8_t i = 0; i < ROW_COUNT; i++)
    {
        rows[i].setState(i == selected ? ListRow::SELECTED : ListRow::NORMAL);
    }
    rows[0].setValue(records.runs[records.mode].active ? "Resume" : "New");
    rows[1].setValue(MODE_NAMES[records.mode]);
    rows[2].setValue(THEMES[Theme::getActive()].name);
    char buf[24];
    for (uint8_t i = 0; i < MODE_COUNT; i++)
    {
        snprintf(buf, sizeof(buf), "%lu", (unsigned long)records.best[i]);
        bestValues[i].setText(buf);
        if (records.bestTile[i] > 0)
        {
            snprintf(buf, sizeof(buf), "%lu", 1UL << records.bestTile[i]);
        }
        else
        {
            snprintf(buf, sizeof(buf), "-");
        }
        bestTiles[i].setText(buf);
        snprintf(buf, sizeof(buf), "%u runs", (unsigned)records.plays[i]);
        bestPlays[i].setText(buf);
        Color c = i == records.mode ? Theme::TEXT : Theme::TEXT_DIM;
        bestNames[i].setColor(c);
        bestValues[i].setColor(c);
        bestTiles[i].setColor(c);
        bestPlays[i].setColor(c);
    }
}

void TitleScreen::onEnter(TFT_eSPI &display)
{
    selected = 0;
    paint(display);
}

void TitleScreen::onExit()
{
    if (logoReady)
    {
        logo.deleteSprite();
        logoReady = false;
    }
    Screen::onExit();
}

void TitleScreen::paint(TFT_eSPI &display)
{
    refresh();
    Screen::onEnter(display);
    if (!logoReady)
    {
        logoReady = logo.createSprite(240, LOGO_TILE) != nullptr;
    }
    logoFrame = 0;
    lastLogo = millis();
    if (!logoReady)
    {
        for (uint8_t i = 0; i < LETTER_COUNT; i++)
        {
            TileArt::tile(tft, LOGO_X + i * (LOGO_TILE + LOGO_GAP), LOGO_Y, LOGO_TILE, LETTER_EXPS[i], LETTERS[i]);
        }
    }
    else
    {
        drawLogo();
    }
}

bool TitleScreen::drawLogo()
{
    logo.fillSprite(Theme::BG);
    bool moving = false;
    for (uint8_t i = 0; i < LETTER_COUNT; i++)
    {
        int16_t frame = (int16_t)logoFrame - i * LETTER_STAGGER;
        if (frame < 0)
        {
            moving = true;
            continue;
        }
        if (frame < SLIDE_FRAMES)
        {
            moving = true;
        }
        int16_t offset = frame < SLIDE_FRAMES ? SLIDE_IN[frame] : 0;
        TileArt::tile(logo, LOGO_X + i * (LOGO_TILE + LOGO_GAP) + offset, 0, LOGO_TILE, LETTER_EXPS[i], LETTERS[i]);
    }
    logo.pushSprite(0, LOGO_Y);
    return moving;
}

void TitleScreen::update(unsigned long now)
{
    if (!logoReady || now - lastLogo < LOGO_FRAME_MS)
    {
        return;
    }
    lastLogo = now;
    bool settled = logoFrame > LETTER_COUNT * LETTER_STAGGER + SLIDE_FRAMES;
    if (!settled)
    {
        drawLogo();
    }
    if (++logoFrame >= REPLAY_FRAMES)
    {
        logoFrame = 0;
    }
}

void TitleScreen::onUpPress()
{
    selected = (selected + ROW_COUNT - 1) % ROW_COUNT;
    refresh();
    sound.playMenu();
}

void TitleScreen::onDownPress()
{
    selected = (selected + 1) % ROW_COUNT;
    refresh();
    sound.playMenu();
}

void TitleScreen::onConfirmPress()
{
    sound.playMenu();
    if (selected == 0)
    {
        screenManager.openModal(&playScreen);
        return;
    }
    if (selected == 1)
    {
        records.mode = (records.mode + 1) % MODE_COUNT;
        refresh();
        save();
        return;
    }
    settings.theme = (settings.theme + 1) % THEME_COUNT;
    settingsChanged();
    paint(tft);
}
