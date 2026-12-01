#ifndef SOUND_MANAGER_H
#define SOUND_MANAGER_H

#include <Arduino.h>
#include "pitches.h"
#include "Volume.h"

enum class SoundMode : uint8_t
{
    ON,
    QUIET, // Only big merges, the goal and the end of a run: no menu blips or slides
    OFF,
    COUNT
};

// playTone() queues its notes, so a run of notes plays in sequence without blocking.
// A move's notes are short enough that a fast player never queues them up.
class SoundManager
{
private:
    int pin;
    SoundMode mode = SoundMode::ON;

    bool allowed(bool important) const
    {
        return mode == SoundMode::ON || (important && mode == SoundMode::QUIET);
    }

public:
    SoundManager(int pin) : pin(pin) {}

    void setMode(SoundMode m) { mode = m; }
    SoundMode getMode() const { return mode; }

    void playMenu()
    {
        if (allowed(false))
        {
            playTone(pin, NOTE_GS7, 60);
        }
    }

    void playSlide()
    {
        if (allowed(false))
        {
            playTone(pin, NOTE_E6, 10);
        }
    }

    // A slide that moved nothing
    void playBump()
    {
        if (allowed(false))
        {
            playTone(pin, NOTE_C4, 18);
        }
    }

    void playPause()
    {
        if (allowed(false))
        {
            playTone(pin, NOTE_A6, 40);
            playTone(pin, NOTE_E6, 60);
        }
    }

    // Climbs a pentatonic scale with the biggest tile the slide made; from a 128 up it counts
    // as important, so Quiet keeps it
    void playMerge(uint8_t exp)
    {
        static const uint16_t NOTES[] = {NOTE_C5, NOTE_D5, NOTE_E5, NOTE_G5, NOTE_A5, NOTE_C6, NOTE_D6,
                                         NOTE_E6, NOTE_G6, NOTE_A6, NOTE_C7, NOTE_D7, NOTE_E7};
        static const uint8_t NOTE_COUNT = sizeof(NOTES) / sizeof(NOTES[0]);
        if (!allowed(exp >= 7))
        {
            return;
        }
        uint8_t i = exp < 2 ? 0 : exp - 2;
        i = i < NOTE_COUNT ? i : NOTE_COUNT - 1;
        playTone(pin, NOTES[i], 14);
        playTone(pin, NOTES[i] * 2, exp >= 7 ? 40 : 22);
    }

    void playGoal()
    {
        if (!allowed(true))
        {
            return;
        }
        playTone(pin, NOTE_C6, 70);
        playTone(pin, NOTE_E6, 70);
        playTone(pin, NOTE_G6, 70);
        playTone(pin, NOTE_C7, 70);
        playTone(pin, NOTE_G6, 70);
        playTone(pin, NOTE_C7, 240);
    }

    void playNoMoves()
    {
        if (!allowed(true))
        {
            return;
        }
        playTone(pin, NOTE_G5, 70);
        playTone(pin, NOTE_DS5, 70);
        playTone(pin, NOTE_C5, 70);
        playTone(pin, NOTE_G4, 220);
    }

    void playRecord()
    {
        if (!allowed(true))
        {
            return;
        }
        playTone(pin, NOTE_A6, 80);
        playTone(pin, NOTE_D7, 80);
        playTone(pin, NOTE_FS7, 80);
        playTone(pin, NOTE_A7, 240);
    }
};

#endif // SOUND_MANAGER_H
