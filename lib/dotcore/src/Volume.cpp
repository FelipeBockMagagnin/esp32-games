#include "Volume.h"
#include <Preferences.h>
#include <driver/ledc.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

static const char *const NAMESPACE = "launcher";
static const char *const KEY_VOLUME = "volume";
static const uint8_t CHANNEL = 0;
static const uint8_t RESOLUTION = 10;
static const char *const NAMES[] = {"Mudo", "Baixo", "Medio", "Alto"};
// The fundamental's amplitude goes as sin(pi * duty): about -26 dB, -14 dB and full
static const uint16_t DUTY[] = {0, 12, 64, 512};

struct ToneMsg
{
    uint8_t pin;
    bool start;
    unsigned int hz;
    unsigned long ms;
};

static QueueHandle_t queue = nullptr;
static volatile Volume level = VOLUME_DEFAULT;
static bool levelSet = false;

const char *volumeName(Volume v)
{
    return NAMES[(uint8_t)v < (uint8_t)Volume::COUNT ? (uint8_t)v : (uint8_t)VOLUME_DEFAULT];
}

uint16_t volumeDuty(Volume v)
{
    return DUTY[(uint8_t)v < (uint8_t)Volume::COUNT ? (uint8_t)v : (uint8_t)VOLUME_DEFAULT];
}

Volume loadVolume()
{
    Preferences prefs;
    if (!prefs.begin(NAMESPACE, true))
    {
        return VOLUME_DEFAULT;
    }
    uint8_t stored = prefs.getUChar(KEY_VOLUME, (uint8_t)VOLUME_DEFAULT);
    prefs.end();
    return stored < (uint8_t)Volume::COUNT ? (Volume)stored : VOLUME_DEFAULT;
}

void saveVolume(Volume v)
{
    Preferences prefs;
    if (prefs.begin(NAMESPACE, false))
    {
        prefs.putUChar(KEY_VOLUME, (uint8_t)v);
        prefs.end();
    }
}

void setVolume(Volume v)
{
    level = v;
    levelSet = true;
}

static int8_t attachedPin = -1;

static void silence()
{
    ledcWrite(CHANNEL, 0);
}

// ledcWriteTone() restarts the timer and plays a period at 50% duty, full volume, before the
// volume's duty lands: a pop at the start of every note. Only the divider changes here.
static void sound(uint8_t pin, unsigned int hz)
{
    if (attachedPin != pin)
    {
        ledcAttachPin(pin, CHANNEL);
        attachedPin = pin;
    }
    // Below this LEDC cannot divide its clock at 10 bits; an octave up keeps the note
    while (hz < 80)
    {
        hz *= 2;
    }
    ledc_set_freq(LEDC_HIGH_SPEED_MODE, LEDC_TIMER_0, hz);
    ledcWrite(CHANNEL, volumeDuty(level));
}

static void toneTask(void *)
{
    ToneMsg msg;
    for (;;)
    {
        xQueueReceive(queue, &msg, portMAX_DELAY);
        if (!msg.start || msg.hz == 0)
        {
            silence();
        }
        else
        {
            sound(msg.pin, msg.hz);
        }
        if (msg.start && msg.ms > 0)
        {
            delay(msg.ms);
            silence();
        }
    }
}

static bool begin()
{
    if (queue != nullptr)
    {
        return true;
    }
    if (!levelSet)
    {
        level = loadVolume();
    }
    ledcSetup(CHANNEL, 1000, RESOLUTION);
    ledcWrite(CHANNEL, 0);
    queue = xQueueCreate(128, sizeof(ToneMsg));
    if (queue == nullptr)
    {
        return false;
    }
    xTaskCreate(toneTask, "toneTask", 3500, nullptr, 1, nullptr);
    return true;
}

void playTone(uint8_t pin, unsigned int hz, unsigned long ms)
{
    if (begin())
    {
        ToneMsg msg = {pin, true, hz, ms};
        xQueueSend(queue, &msg, portMAX_DELAY);
    }
}

void stopTone(uint8_t pin)
{
    if (begin())
    {
        ToneMsg msg = {pin, false, 0, 0};
        xQueueSend(queue, &msg, portMAX_DELAY);
    }
}
