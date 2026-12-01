#include <Arduino.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include "Backlight.h"
#include "ButtonManager.h"
#include "Launcher.h"
#include "Volume.h"
#include "DataFile.h"

#ifdef DEV_MODE
#define LCR_SETTING_LOG_LEVEL 1
#define LCR_FPS_GET_MS millis()
#endif

#include "LicarConfig.h"

// The board is held on its side, turned a quarter counterclockwise from the other games, so the D-pad
// sits under the right thumb. Each button is named for the way it points held like that: the
// arrow the other games call Up now points left.
static const uint8_t ROTATION = (DISPLAY_ROTATION + 1) % 4;
const int RIGHT_BUTTON_PIN = 22;
const int CONFIRM_BUTTON_PIN = 27;
const int UP_BUTTON_PIN = 23;
const int DOWN_BUTTON_PIN = 26;
const int LEFT_BUTTON_PIN = 19;
const int BUZZER_PIN = 32;

static const unsigned long DEBOUNCE_MS = 15;
// Holding OK this long is the game's B: the menu, or back out of it
static const unsigned long HOLD_MS = 400;
static const char *const NVS_NAMESPACE = "licar";
static const char *const DATA_KEY = "data";
static const char *const SETTINGS_KEY = "settings";

static const int SRC_W = LCR_SETTING_RESOLUTION_X;
static const int SRC_H = LCR_SETTING_RESOLUTION_Y;
static const int OUT_W = SRC_W * 2;
static const int BAND_SRC_ROWS = 4;
static const int BAND_OUT_ROWS = BAND_SRC_ROWS * 2;

TFT_eSPI tft = TFT_eSPI();
Backlight backlight(TFT_BL);
Preferences prefs;
Button rightButton = Button(RIGHT_BUTTON_PIN, DEBOUNCE_MS);
Button confirmButton = Button(CONFIRM_BUTTON_PIN, DEBOUNCE_MS);
Button upButton = Button(UP_BUTTON_PIN, DEBOUNCE_MS);
Button downButton = Button(DOWN_BUTTON_PIN, DEBOUNCE_MS);
Button leftButton = Button(LEFT_BUTTON_PIN, DEBOUNCE_MS);

// Two pixels to a word, so the frame may sit in IRAM, which takes only whole words
uint32_t *screen = nullptr;
uint16_t *band[2] = {nullptr, nullptr};
bool dma = false;
uint8_t keys[LCR_KEYS_TOTAL];
unsigned long okSince = 0;
bool okHeld = false;
bool okHoldFired = false;
bool pulseA = false;
bool pulseB = false;

DataFile dataFile;
uint8_t savedSettings[2];

// A sound effect is a pitch sliding from one frequency to another, walked one loop at a time so
// only a change of note reaches the buzzer
struct Sweep
{
    uint16_t fromHz, toHz, ms;
    uint8_t rank;
};

// Indexed as audio.h: none, click, small crash, big crash, accelerator, fan
static const Sweep SWEEPS[] = {
    {0, 0, 0, 0}, {1800, 1800, 25, 1}, {240, 90, 90, 3}, {170, 40, 260, 4}, {500, 1600, 320, 2}, {300, 520, 360, 2},
};
const Sweep *sweep = nullptr;
unsigned long sweepStart = 0;
uint16_t note = 0;

#ifdef DEV_MODE
unsigned long statFrames = 0;
unsigned long statSince = 0;
#endif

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
    if (sweep == nullptr)
    {
        return;
    }
    unsigned long t = now - sweepStart;
    if (t >= sweep->ms)
    {
        sweep = nullptr;
        playNote(0);
        return;
    }
    int32_t hz = sweep->fromHz + ((int32_t)sweep->toHz - sweep->fromHz) * (int32_t)t / sweep->ms;
    playNote((uint16_t)hz);
}

void licarSound(uint8_t sound)
{
    if (!LCR_audio.on || sound == LCR_SOUND_NONE || sound >= sizeof(SWEEPS) / sizeof(SWEEPS[0]))
    {
        return;
    }
    if (sweep != nullptr && SWEEPS[sound].rank < sweep->rank)
    {
        return;
    }
    sweep = &SWEEPS[sound];
    sweepStart = millis();
    note = 0;
    updateSound(sweepStart);
}

void LCR_drawPixel(unsigned long index, uint16_t color)
{
    uint32_t *pair = screen + (index >> 1);
    *pair = index & 1 ? (*pair & 0x0000ffff) | (uint32_t)color << 16 : (*pair & 0xffff0000) | color;
}

void LCR_sleep(uint16_t timeMs)
{
}

uint8_t LCR_keyPressed(uint8_t key)
{
    return key < LCR_KEYS_TOTAL ? keys[key] : 0;
}

void LCR_log(const char *str)
{
    Serial.println(str);
}

char LCR_getNextDataFileChar(void)
{
    return dataFile.next();
}

void LCR_appendDataStr(const char *str)
{
    if (dataFile.append(str))
    {
        prefs.putBytes(DATA_KEY, dataFile.bytes(), dataFile.size());
    }
}

void loadData()
{
    char saved[DataFile::KEEP];
    size_t len = prefs.getBytesLength(DATA_KEY);
    if (len > 0 && len <= sizeof(saved))
    {
        dataFile.load(saved, prefs.getBytes(DATA_KEY, saved, len));
    }
}

void loadSettings()
{
    uint8_t settings[2] = {1, LCR_CAMERA_MODE_DRIVE};
    if (prefs.getBytesLength(SETTINGS_KEY) == sizeof(settings))
    {
        prefs.getBytes(SETTINGS_KEY, settings, sizeof(settings));
    }
    LCR_audio.on = settings[0] != 0;
    LCR_game.cameraMode = settings[1] % LCR_CAMERA_MODE_FREE;
    LCR_rendererSetCarVisibility(LCR_game.cameraMode != LCR_CAMERA_MODE_INSIDE);
    memcpy(savedSettings, settings, sizeof(settings));
}

// Sound and camera are the menu's settings; the free camera is never kept, so a restart is
// always behind the car
void saveSettings()
{
    uint8_t settings[2] = {LCR_audio.on, (uint8_t)(LCR_game.cameraMode % LCR_CAMERA_MODE_FREE)};
    if (memcmp(settings, savedSettings, sizeof(settings)) != 0)
    {
        prefs.putBytes(SETTINGS_KEY, settings, sizeof(settings));
        memcpy(savedSettings, settings, sizeof(settings));
    }
}

// Five buttons stand in for the game's six: a tap of OK is A (go, restart the race) as it is
// let go, and holding it is B (the menu, or back out of it), so neither needs a chord
void readKeys(unsigned long now)
{
    bool ok = confirmButton.isDown();
    if (ok && !okHeld)
    {
        okSince = now;
        okHoldFired = false;
    }
    else if (ok && !okHoldFired && now - okSince >= HOLD_MS)
    {
        okHoldFired = true;
        pulseB = true;
    }
    else if (!ok && okHeld && !okHoldFired)
    {
        pulseA = true;
    }
    okHeld = ok;

    keys[LCR_KEY_UP] = upButton.isDown();
    keys[LCR_KEY_DOWN] = downButton.isDown();
    keys[LCR_KEY_LEFT] = leftButton.isDown();
    keys[LCR_KEY_RIGHT] = rightButton.isDown();
    keys[LCR_KEY_A] = pulseA;
    keys[LCR_KEY_B] = pulseB;
}

// 160x120 doubled to the full 320x240, one band drawn while the last one goes out by DMA. The
// game draws RGB565 and the panel takes it high byte first.
void pushFrame()
{
    uint8_t buffer = 0;
    tft.startWrite();
    for (int top = 0; top < SRC_H; top += BAND_SRC_ROWS)
    {
        uint16_t *out = band[buffer];
        const uint32_t *src = screen + top * SRC_W / 2;
        for (int row = 0; row < BAND_SRC_ROWS; row++)
        {
            uint32_t *line = (uint32_t *)(out + row * 2 * OUT_W);
            for (int x = 0; x < SRC_W; x += 2)
            {
                uint32_t pair = *src++;
                uint32_t left = (pair & 0xff) << 8 | (pair >> 8 & 0xff);
                uint32_t right = (pair >> 16 & 0xff) << 8 | pair >> 24;
                *line++ = left << 16 | left;
                *line++ = right << 16 | right;
            }
            line -= OUT_W / 2;
            memcpy(out + (row * 2 + 1) * OUT_W, line, OUT_W * sizeof(uint16_t));
        }
        if (dma)
        {
            tft.pushImageDMA(0, top * 2, OUT_W, BAND_OUT_ROWS, out);
            buffer ^= 1;
        }
        else
        {
            tft.pushImage(0, top * 2, OUT_W, BAND_OUT_ROWS, out);
        }
    }
    if (dma)
    {
        tft.dmaWait();
    }
    tft.endWrite();
}

void halt(const char *message)
{
    Serial.println(message);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(message, 8, 8);
    while (true)
    {
        delay(1000);
    }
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
    // Holding Up and Down while the board powers on wipes the save
    if (digitalRead(UP_BUTTON_PIN) == LOW && digitalRead(DOWN_BUTTON_PIN) == LOW)
    {
        prefs.clear();
        Serial.println("Save erased");
    }

    tft.init();
    tft.setRotation(ROTATION);
    tft.fillScreen(TFT_BLACK);
    backlight.begin();
    backlight.setFull();

    bool allocated = licarAllocate();
    screen = (uint32_t *)licarZeroed(SRC_W * SRC_H * sizeof(uint16_t), MALLOC_CAP_32BIT);
    band[0] = (uint16_t *)heap_caps_malloc(OUT_W * BAND_OUT_ROWS * sizeof(uint16_t), MALLOC_CAP_DMA);
    band[1] = (uint16_t *)heap_caps_malloc(OUT_W * BAND_OUT_ROWS * sizeof(uint16_t), MALLOC_CAP_DMA);
#ifdef DEV_MODE
    Serial.printf("heap free %u, largest block %u\n", heap_caps_get_free_size(MALLOC_CAP_8BIT),
                  heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
#endif
    if (!allocated || screen == nullptr || band[0] == nullptr || band[1] == nullptr)
    {
        halt("Licar: out of memory");
    }
    dma = tft.initDMA();

    loadData();
    LCR_gameInit(0, nullptr);
    loadSettings();
#ifdef DEV_MODE
    statSince = millis();
#endif
}

void loop()
{
    rightButton.loop();
    confirmButton.loop();
    upButton.loop();
    downButton.loop();
    leftButton.loop();
    unsigned long now = millis();
    readKeys(now);
    updateSound(now);

    // The game counts how many steps a key has been held to repeat it in the menu, so it steps
    // only when a physics tick or a frame is due, as its LCR_sleep() would have it
    if ((int32_t)(now - LCR_game.nextRacingTickTime) < 0 && (int32_t)(now - LCR_game.nextRenderFrameTime) < 0 &&
        LCR_game.state != LCR_GAME_STATE_LOADING && LCR_game.state != LCR_GAME_STATE_LOADED)
    {
        return;
    }

    uint32_t frameTime = LCR_game.nextRenderFrameTime;
    if (!LCR_gameStep(now))
    {
        playNote(0);
        returnToLauncher();
        ESP.restart();
    }
    pulseA = false;
    pulseB = false;
    saveSettings();
    if (LCR_game.nextRenderFrameTime == frameTime && LCR_game.state != LCR_GAME_STATE_LOADING)
    {
        return;
    }
    pushFrame();

#ifdef DEV_MODE
    statFrames++;
    now = millis();
    if (now - statSince >= 5000)
    {
        Serial.printf("fps %.1f\n", statFrames * 1000.0f / (now - statSince));
        statFrames = 0;
        statSince = now;
    }
#endif
}
