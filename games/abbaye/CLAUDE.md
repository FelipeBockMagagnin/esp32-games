# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

L'Abbaye des Morts, Locomalito's platformer (2010), ported to an ESP32 with a 240x320 ILI9341 SPI display, five push buttons and a passive buzzer (the same board as `games/idle`). PlatformIO + Arduino framework, C++ front end around upstream's C. The game is `src/abbaye/`, **vendored** from `https://github.com/nevat/abbayedesmorts-gpl` (commit `c971eb0`, 2026-07-03): code GPL v3 (`src/abbaye/COPYING`), graphics and sounds CC-BY 3.0 by Locomalito and Gryzor87, credits that must stay in `game.json`'s description. Left out: `main.c` (the state loop is `loop()` in `src/main.cpp`) and `loading.c` (`src/Loading.c` reads from flash instead of files). **The one change** to the vendored code is in `game.c`: its map and enemy tables, 80 KB, come from the front end's heap instead of the stack. Mark any other change the same way (an `ESP32 port:` comment).

## Code style

**Comment sparingly.** Write a comment only when the code cannot say it: a non-obvious constraint, a hardware quirk, or why something that looks wrong is deliberate. Do not narrate what the next line does, restate a name, label sections, or explain a change in a comment (that goes in the commit). Leave `src/abbaye/` as upstream wrote it; a change goes through the SDL stand-in or the front end.

## Commands

`pio` is not on `PATH`; it lives at `~/.platformio/penv/bin/pio`.

```bash
pio run                              # Build
pio run -t upload -t monitor         # Flash and open the serial monitor (115200)
pio run -e dev -t upload -t monitor  # Dev build: heap at boot, fps and heap every 5 s
tools/shot.sh out.png [key:frames]...  # The game on the PC: plays the buttons (up down left right ok wait), saves the frame
python3 -I tools/convert.py <abbayedesmorts-gpl checkout>  # Rewrite src/Assets.c
```

`tools/shot.sh` fails unless the game itself (not the title or the story) is on screen at the end, so `shot.sh out.png wait:30 ok:2 wait:30 ok:2 wait:60` is the smoke test after touching the stand-in. `screen.png` is one of its frames, drawn by `tools/make_mockups.py`.

## Hardware

- **All TFT_eSPI setup lives in the repo root's `common.ini` (`[board]`)**.
- **Landscape**, as in `games/anarch`: held a quarter turn counterclockwise from the other games, D-pad under the right thumb. The pins at the top of `src/main.cpp` are named for the way each button points held like that.
- **Backlight** (`TFT_BL`, 21) is PWM on LEDC channel 4 (`Backlight` in `lib/dotcore`). It never dims.
- Hold Up + Down while powering on to forget the settings; hold Confirm to open the game menu (`returnToLauncher()`). The pause menu's "Menu de jogos" row goes there too, shown only when the launcher is installed.

## Architecture

Upstream's screens each run their own loop until they hand over to the next (`state`), blocking on `SDL_Delay()` and on `renderpresent()`, which waits for the next 1/60 s: the game counts its time in frames of a 60 Hz screen. `loop()` calls one screen at a time, as upstream's `main()` did.

- **`src/sdl/`** declares just the SDL2, SDL_image and SDL_mixer the game calls; **`src/Sdl.c`** implements them over `Platform.h`, which `src/main.cpp` implements for the board and `tools/shot.cpp` for the PC. Textures are pictures of `src/Assets.c`, looked up by file name; `SDL_RenderCopyEx` blits palette indices into the 256x192 frame, honouring the colour key and flips, scaling nearest-neighbour only where upstream asks for it.
- **`src/Assets.c`** is written by `tools/convert.py`: one palette of 255 colours (index 255 is transparent), of which the game over and red parchment pictures, with too many colours for it, share what is left. The sprite sheets (`tiles`, both graphics sets, and `fonts`) are raw indices; the full-screen pictures are run-length encoded by row. The title's lines on the PC's keys are blanked.
- **Picture:** `src/Scale.h` draws the frame at 5/4, 320x240, each 8x8 cell as 10x10. `abbaye_present()` hashes each cell and sends only the runs of cells that changed, by DMA from two buffers in turn: a whole frame takes longer to send than 1/60 s, a room change one frame or two.
- **Controls** (`readButtons()` in `Sdl.c`) become SDL events: Left/Right/Down are the arrow keys, OK the pad's A (jump; start; next parchment), Down also the pad's X (the title's instructions). Up opens the pause menu (`abbaye_menu()`), which answers with the pad's Y (change graphics set) or Back (quit to the title). A button held when the menu closes stays out of the game until let go.
- **Sound:** the seven effects are pitch slides (`EFFECTS` in `main.cpp`) read off upstream's recordings, walked in `updateSound()`; a lesser one never cuts a bigger one (death, mechanisms). No music: it is recorded audio. Sound on/off is a pause menu row.

### Persistence
NVS namespace `abbaye`: `graphics` (0 the 8-bit set, 1 the 16-bit one), written when the game changes it, and `sound`. Like upstream, the game itself saves nothing.
