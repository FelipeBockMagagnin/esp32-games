#include <Arduino.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include "Backlight.h"
#include "ButtonManager.h"
#include "Launcher.h"
#include "Volume.h"
#include "Assets.h"
#include "Scale.h"

extern "C" {
#include "startscreen.h"
#include "history.h"
#include "game.h"
#include "gameover.h"
#include "ending.h"
uint (*abbaye_stagedata)[22][32];
int (*abbaye_enemydata)[7][15];
}

// The board is held on its side, turned a quarter counterclockwise from the other games, so the D-pad
// sits under the right thumb. Each button is named for the way it points held like that.
static const uint8_t ROTATION = (DISPLAY_ROTATION + 1) % 4;
const int RIGHT_BUTTON_PIN = 22;
const int CONFIRM_BUTTON_PIN = 27;
const int UP_BUTTON_PIN = 23;
const int DOWN_BUTTON_PIN = 26;
const int LEFT_BUTTON_PIN = 19;
const int BUZZER_PIN = 32;

static const unsigned long DEBOUNCE_MS = 15;
static const char *const NVS_NAMESPACE = "abbaye";
static const char *const GRAPHICS_KEY = "graphics";
static const char *const SOUND_KEY = "sound";

enum
{
    STATE_TITLE,
    STATE_HISTORY,
    STATE_GAME,
    STATE_GAME_OVER,
    STATE_ENDING
};

static const int CELLS_X = FRAME_W / CELL;
static const int CELLS_Y = FRAME_H / CELL;

TFT_eSPI tft = TFT_eSPI();
Backlight backlight(TFT_BL);
Preferences prefs;
Button rightButton = Button(RIGHT_BUTTON_PIN, DEBOUNCE_MS);
Button confirmButton = Button(CONFIRM_BUTTON_PIN, DEBOUNCE_MS);
Button upButton = Button(UP_BUTTON_PIN, DEBOUNCE_MS);
Button downButton = Button(DOWN_BUTTON_PIN, DEBOUNCE_MS);
Button leftButton = Button(LEFT_BUTTON_PIN, DEBOUNCE_MS);

uint16_t palette[256];
uint16_t band[2][OUT_W * OUT_CELL];
uint32_t shown[CELLS_Y][CELLS_X];
bool repaint = true;
bool dma = false;
bool launcherShown = false;
bool soundOn = true;
uint8_t state = STATE_TITLE;
uint8_t grapset = 0;
uint8_t savedGrapset = 0;
uint8_t fullscreen = 0;

#ifdef DEV_MODE
unsigned long statFrames = 0;
unsigned long statSince = 0;
#endif

// An effect is a few pitch slides (0 Hz rests), walked one loop at a time so only a change of note
// reaches the buzzer. Read off upstream's recordings of each.
struct Slide
{
    uint16_t fromHz, toHz, ms;
};

struct Effect
{
    const Slide *slides;
    uint8_t count;
    uint8_t priority;
};

static const Slide SHOOT[] = {{1400, 200, 110}};
static const Slide DOOR[] = {{140, 90, 120}, {0, 0, 60}, {120, 70, 220}};
static const Slide ITEM[] = {{392, 392, 60}, {523, 523, 60}, {659, 659, 60}, {784, 784, 60}, {988, 988, 110}};
static const Slide JUMP[] = {{262, 220, 60}, {0, 0, 20}, {110, 100, 80}};
static const Slide SLASH[] = {{1100, 450, 140}};
static const Slide MECHANISM[] = {{300, 300, 70},   {2500, 2500, 80}, {0, 0, 100},      {2500, 2500, 80},
                                  {0, 0, 100},      {2500, 2500, 80}, {0, 0, 100},      {2500, 2500, 80},
                                  {0, 0, 100},      {2500, 2500, 80}, {0, 0, 100},      {1055, 1055, 60},
                                  {925, 925, 60},   {732, 732, 60},   {710, 710, 60},   {516, 516, 80}};
static const Slide DEATH[] = {{2217, 2217, 60}, {1981, 1981, 60}, {1873, 1873, 60}, {1658, 1658, 60},
                              {1571, 1571, 60}, {1399, 1399, 60}, {1313, 1313, 60}, {1184, 1184, 60},
                              {1119, 1119, 200}, {0, 0, 40},      {110, 110, 700}};

#define EFFECT(slides, priority) {slides, sizeof(slides) / sizeof(slides[0]), priority}
// Indexed as Loading.c's EFFECTS
static const Effect EFFECTS[] = {EFFECT(SHOOT, 1), EFFECT(DOOR, 2),      EFFECT(ITEM, 2), EFFECT(JUMP, 1),
                                 EFFECT(SLASH, 1), EFFECT(MECHANISM, 3), EFFECT(DEATH, 3)};

const Effect *effect = nullptr;
uint8_t slide = 0;
unsigned long slideStart = 0;
uint16_t note = 0;

void playNote(uint16_t hz)
{
    if (hz == note)
    {
        return;
    }
    note = hz;
    if (hz == 0)
    {
        stopTone(BUZZER_PIN);
    }
    else
    {
        playTone(BUZZER_PIN, hz);
    }
}

void updateSound(unsigned long now)
{
    while (effect != nullptr && now - slideStart >= effect->slides[slide].ms)
    {
        slideStart += effect->slides[slide].ms;
        if (++slide == effect->count)
        {
            effect = nullptr;
        }
    }
    if (effect == nullptr)
    {
        playNote(0);
        return;
    }
    const Slide &s = effect->slides[slide];
    int32_t t = now - slideStart;
    playNote((uint16_t)(s.fromHz + ((int32_t)s.toHz - s.fromHz) * t / s.ms));
}

extern "C" void abbaye_sound(uint8_t index)
{
    if (!soundOn || index >= sizeof(EFFECTS) / sizeof(EFFECTS[0]))
    {
        return;
    }
    // A lesser effect never cuts a bigger one short
    if (effect != nullptr && EFFECTS[index].priority < effect->priority)
    {
        return;
    }
    effect = &EFFECTS[index];
    slide = 0;
    slideStart = millis();
    updateSound(slideStart);
}

void loopButtons()
{
    rightButton.loop();
    confirmButton.loop();
    upButton.loop();
    downButton.loop();
    leftButton.loop();
}

extern "C" uint8_t abbaye_buttons(void)
{
    loopButtons();
    return (upButton.isDown() ? BUTTON_UP : 0) | (downButton.isDown() ? BUTTON_DOWN : 0) |
           (leftButton.isDown() ? BUTTON_LEFT : 0) | (rightButton.isDown() ? BUTTON_RIGHT : 0) |
           (confirmButton.isDown() ? BUTTON_OK : 0);
}

extern "C" void abbaye_idle(void)
{
    loopButtons();
    updateSound(millis());
    delay(1);
}

extern "C" uint32_t abbaye_micros(void)
{
    return micros();
}

static uint32_t cellHash(int cx, int cy)
{
    const uint32_t *word = abbaye_frame + (cy * CELL * FRAME_W + cx * CELL) / 4;
    uint32_t h = 2166136261u;
    for (int row = 0; row < CELL; row++, word += FRAME_W / 4)
    {
        h = (h ^ word[0]) * 16777619u;
        h = (h ^ word[1]) * 16777619u;
    }
    return h;
}

// Only the cells that changed since the last frame go to the panel: a room is mostly still, and
// the whole of it takes longer to send than a frame lasts
extern "C" void abbaye_present(void)
{
    uint8_t buffer = 0;
    tft.startWrite();
    for (int cy = 0; cy < CELLS_Y; cy++)
    {
        bool dirty[CELLS_X];
        for (int cx = 0; cx < CELLS_X; cx++)
        {
            uint32_t h = cellHash(cx, cy);
            dirty[cx] = repaint || h != shown[cy][cx];
            shown[cy][cx] = h;
        }
        for (int cx = 0; cx < CELLS_X;)
        {
            if (!dirty[cx])
            {
                cx++;
                continue;
            }
            int n = 1;
            while (cx + n < CELLS_X && dirty[cx + n])
            {
                n++;
            }
            uint16_t *out = band[buffer];
            scaleCells(palette, cx, n, cy, out);
            if (dma)
            {
                tft.pushImageDMA(cx * OUT_CELL, cy * OUT_CELL, n * OUT_CELL, OUT_CELL, out);
                buffer ^= 1;
            }
            else
            {
                tft.pushImage(cx * OUT_CELL, cy * OUT_CELL, n * OUT_CELL, OUT_CELL, out);
            }
            cx += n;
        }
    }
    if (dma)
    {
        tft.dmaWait();
    }
    tft.endWrite();
    repaint = false;

    if (grapset != savedGrapset)
    {
        savedGrapset = grapset;
        prefs.putUChar(GRAPHICS_KEY, grapset);
    }
#ifdef DEV_MODE
    statFrames++;
    unsigned long now = millis();
    if (now - statSince >= 5000)
    {
        Serial.printf("fps %.1f, heap %u\n", statFrames * 1000.0f / (now - statSince), ESP.getFreeHeap());
        statFrames = 0;
        statSince = now;
    }
#endif
}

enum MenuRow
{
    ROW_RESUME,
    ROW_GRAPHICS,
    ROW_SOUND,
    ROW_TITLE,
    ROW_LAUNCHER
};

static const int MENU_W = 220;
static const int ROW_H = 26;
static const uint16_t MENU_BG = 0x0000;
static const uint16_t MENU_INK = 0xFFFF;
static const uint16_t MENU_GOLD = 0xFE60;

const char *rowLabel(MenuRow row)
{
    switch (row)
    {
    case ROW_RESUME:
        return "Continuar";
    case ROW_GRAPHICS:
        return grapset ? "Visual: 16 bits" : "Visual: 8 bits";
    case ROW_SOUND:
        return soundOn ? "Som: ligado" : "Som: desligado";
    case ROW_TITLE:
        return "Tela inicial";
    default:
        return "Menu de jogos";
    }
}

void drawMenu(const MenuRow *rows, int count, int selected)
{
    int h = 40 + count * ROW_H;
    int x = (OUT_W - MENU_W) / 2;
    int y = (OUT_H - h) / 2;
    tft.fillRect(x, y, MENU_W, h, MENU_BG);
    tft.drawRect(x, y, MENU_W, h, MENU_GOLD);
    tft.drawRect(x + 2, y + 2, MENU_W - 4, h - 4, MENU_GOLD);
    tft.setTextSize(2);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(MENU_GOLD, MENU_BG);
    tft.drawString("Pausa", OUT_W / 2, y + 10);
    for (int i = 0; i < count; i++)
    {
        int ry = y + 34 + i * ROW_H;
        bool on = i == selected;
        tft.fillRect(x + 8, ry, MENU_W - 16, ROW_H - 4, on ? MENU_GOLD : MENU_BG);
        tft.setTextColor(on ? MENU_BG : MENU_INK, on ? MENU_GOLD : MENU_BG);
        tft.drawString(rowLabel(rows[i]), OUT_W / 2, ry + 3);
    }
}

// Up/Down choose, OK takes the row, Left goes back to the game. The game waits meanwhile.
extern "C" int abbaye_menu(void)
{
    playNote(0);
    effect = nullptr;
    MenuRow rows[5];
    int count = 0;
    rows[count++] = ROW_RESUME;
    rows[count++] = ROW_GRAPHICS;
    rows[count++] = ROW_SOUND;
    if (state == STATE_GAME || state == STATE_HISTORY)
    {
        rows[count++] = ROW_TITLE;
    }
    if (launcherShown)
    {
        rows[count++] = ROW_LAUNCHER;
    }
    int selected = 0;
    upButton.wasPressed();
    downButton.wasPressed();
    leftButton.wasPressed();
    rightButton.wasPressed();
    confirmButton.wasPressed();
    drawMenu(rows, count, selected);

    int choice = -1;
    while (choice < 0)
    {
        loopButtons();
        if (upButton.wasPressed())
        {
            selected = (selected + count - 1) % count;
            drawMenu(rows, count, selected);
        }
        if (downButton.wasPressed())
        {
            selected = (selected + 1) % count;
            drawMenu(rows, count, selected);
        }
        if (leftButton.wasPressed())
        {
            choice = MENU_RESUME;
        }
        if (confirmButton.wasPressed())
        {
            switch (rows[selected])
            {
            case ROW_RESUME:
                choice = MENU_RESUME;
                break;
            case ROW_GRAPHICS:
                choice = MENU_GRAPHICS;
                break;
            case ROW_SOUND:
                soundOn = !soundOn;
                prefs.putBool(SOUND_KEY, soundOn);
                drawMenu(rows, count, selected);
                break;
            case ROW_TITLE:
                choice = MENU_TITLE;
                break;
            case ROW_LAUNCHER:
                returnToLauncher();
                break;
            }
        }
        delay(5);
    }
    repaint = true;
    abbaye_present();
    return choice;
}

void setup()
{
    Serial.begin(115200);

    rightButton.setup();
    confirmButton.setup();
    upButton.setup();
    downButton.setup();
    leftButton.setup();
    delay(100);

    // Holding Confirm while the board powers on opens the game menu, if the site installed one
    if (digitalRead(CONFIRM_BUTTON_PIN) == LOW)
    {
        returnToLauncher();
    }

    prefs.begin(NVS_NAMESPACE, false);
    // Holding Up and Down while the board powers on forgets the settings
    if (digitalRead(UP_BUTTON_PIN) == LOW && digitalRead(DOWN_BUTTON_PIN) == LOW)
    {
        prefs.clear();
        Serial.println("Settings erased");
    }
    grapset = savedGrapset = prefs.getUChar(GRAPHICS_KEY, 0) ? 1 : 0;
    soundOn = prefs.getBool(SOUND_KEY, true);

    launcherShown = launcherInstalled();
    for (int i = 0; i < 256; i++)
    {
        palette[i] = (uint16_t)(ABBAYE_PALETTE[i] << 8 | ABBAYE_PALETTE[i] >> 8);
    }

    tft.init();
    tft.setRotation(ROTATION);
    dma = tft.initDMA();
    tft.fillScreen(TFT_BLACK);
    backlight.begin();
    backlight.setFull();

    abbaye_stagedata = (uint(*)[22][32])malloc(sizeof(uint) * 25 * 22 * 32);
    abbaye_enemydata = (int(*)[7][15])malloc(sizeof(int) * 25 * 7 * 15);
    if (abbaye_stagedata == nullptr || abbaye_enemydata == nullptr)
    {
        tft.setTextColor(TFT_WHITE, TFT_BLACK);
        tft.drawString("Sem memoria", 10, 10, 2);
        for (;;)
        {
            delay(1000);
        }
    }
#ifdef DEV_MODE
    Serial.printf("heap after boot %u, largest block %u\n", ESP.getFreeHeap(), ESP.getMaxAllocHeap());
    statSince = millis();
#endif
}

// Each screen of the game runs until it hands over to the next, as upstream's main() does
void loop()
{
    switch (state)
    {
    case STATE_TITLE:
        startscreen(nullptr, &state, &grapset, &fullscreen);
        break;
    case STATE_HISTORY:
        history(nullptr, &state, &grapset, &fullscreen);
        break;
    case STATE_GAME:
        game(nullptr, &state, &grapset, &fullscreen);
        break;
    case STATE_GAME_OVER:
        gameover(nullptr, &state);
        break;
    case STATE_ENDING:
        ending(nullptr, &state);
        break;
    default:
        state = STATE_TITLE;
    }
}
