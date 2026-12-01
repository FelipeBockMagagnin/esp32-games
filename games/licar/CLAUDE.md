# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Licar, the public-domain (CC0, code and art) 3D racing game by drummyfish, ported to an ESP32 with a 240x320 ILI9341 SPI display, five push buttons and a passive buzzer (the same board as `games/idle`). PlatformIO + Arduino framework, C++. The whole game, its renderer (small3dlib) and its physics (tinyphysicsengine) are `src/licar/`, **vendored unchanged** from `https://git.coom.tech/drummyfish/Licar` (commit `3fc1f3e`, 2026-11-24; the frontends, assets and media were left out); this project is only its front end, `src/main.cpp`, modelled on upstream's `frontend_ringo.ino`.

## Code style

**Comment sparingly.** Write a comment only when the code cannot say it: a non-obvious constraint, a hardware quirk, or why something that looks wrong is deliberate. Do not narrate what the next line does, restate a name, label sections, or explain a change in a comment (that goes in the commit). Never edit `src/licar/`: a change goes through its `#define`s in `src/LicarConfig.h` or in the front end.

## Commands

`pio` is not on `PATH`; it lives at `~/.platformio/penv/bin/pio`.

```bash
pio run                              # Build
pio run -t upload -t monitor         # Flash and open the serial monitor (115200)
pio run -e dev -t upload -t monitor  # Dev build: heap at boot, fps every 5 s, the game's us/frame
tools/test.sh                        # The data file, written and read back by the game on the PC
tools/shot.sh out.png <map> [key:frames]...  # The game on the PC: picks a map, races, saves the frame
```

`tools/shot.sh` fails if the race never starts, so it doubles as a smoke test after touching `LicarConfig.h`. `screen.png` is one of its frames (LCtiny3), drawn by `tools/make_mockups.py`. Maps count from 0: LC1 to LC5, then LCtiny1 to LCtiny5.

## Hardware

- **All TFT_eSPI setup lives in the repo root's `common.ini` (`[board]`)**.
- **Landscape**, as in `games/anarch`: held a quarter turn counterclockwise from the other games, D-pad under the right thumb. The pins at the top of `src/main.cpp` are named for the way each button points held like that.
- **Backlight** (`TFT_BL`, 21) is PWM on LEDC channel 4 (`Backlight` in `lib/dotcore`). It never dims.
- Hold Up + Down while powering on to erase the save; hold Confirm to open the game menu (`returnToLauncher()`). The game's own menu row "exit" goes to the launcher too, or restarts the board when there is none.

## Architecture

**No blocking `delay()` outside setup**; `LCR_sleep` does nothing, and `loop()` calls `LCR_gameStep()` only when a physics tick or a frame is due, since the game counts steps to repeat a held key in its menu.

- **Memory.** Static DRAM ends at about 124 KB on this core (Bluetooth reserves the rest), less than the z-buffer and the map's mesh. `LicarConfig.h` turns the game's three big variables (`S3L_zBuffer`, `LCR_renderer`, `LCR_currentMap`) into pointers by `#define` before including `game.h`, and `licarAllocate()` fills them from the heap, biggest first: the renderer (~99 KB, sized for LC4, the biggest map) and the z-buffer (77 KB) each need a heap region of their own. The z-buffer and the frame are only ever touched a whole word at a time, so they may land in IRAM (`MALLOC_CAP_32BIT`); that is why the frame packs two pixels to a word and `LCR_drawPixel` reads, masks and writes one. `pio run -e dev` prints the heap left after boot. Out of memory shows a message instead of starting.
- **Picture:** 160x120 at up to 30 fps, no perspective correction, no particles or wheel animation. `pushFrame()` doubles it to 320x240 in bands of 4 source rows, byte-swapped for the panel and pushed by DMA from two buffers in turn.
- **Controls** (`readKeys()`): Up accelerates, Down brakes and reverses, Left/Right steer. OK is the game's A as it is let go (start, restart the race, confirm in the menu) and its B once held 400 ms (open the menu, or back out of it). No chords.
- **Sound:** the game's five effects (click, two crashes, accelerator, fan) come through `LCR_PLAY_SOUND_CALLBACK` as pitch sweeps (`SWEEPS`), walked in `updateSound()`; a lower-ranked one never cuts a higher one. No engine and no music: the game's 8 kHz sample stream does not fit a buzzer. Sound on/off is the game's own menu row.

### Persistence
NVS namespace `licar`. `settings`: sound on/off and the camera mode (never the free camera), written when either changes. `data`: the game's data file, the user part it appends replays (`#R`) and beaten maps (`#B`) to. `src/DataFile.h` holds it in RAM; each time the game ends an entry with a newline it keeps the newest replay of each map and every beaten map, drops the oldest replays until the file fits 2 KB (every game shares the 20 KB NVS partition), and the front end saves it.
