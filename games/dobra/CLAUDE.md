# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Dobra, the sliding-and-merging number puzzle, for an ESP32 with a 240x320 ILI9341 SPI display, five push buttons and a passive buzzer (the same board as `games/idle`). PlatformIO + Arduino framework, C++. Its engine (core, settings, saves, screens) came from `games/empilha`. Three boards (3x3, 4x4, 5x5), each with a goal tile, a best score, a best tile and a run saved in progress; five themes.

**It is an original game in the genre, never a copy of one.** The name, the look, the font and the sounds are our own: never use the name of the best-known game of this kind, its beige-and-orange tile colours or its layout. The rules (powers of two, a 2 nine times in ten, a 4 otherwise) are the genre's.

## Code style

**Comment sparingly.** Write a comment only when the code cannot say it: a non-obvious constraint, a hardware quirk, or why something that looks wrong is deliberate. Do not narrate what the next line does, restate a name, label sections, or explain a change in a comment (that goes in the commit).

## Commands

`pio` is not on `PATH`; it lives at `~/.platformio/penv/bin/pio`.

```bash
pio run                              # Build
pio run -t upload -t monitor         # Flash and open the serial monitor (115200)
pio run -e dev -t upload -t monitor  # Dev build: serial commands screen <i>, shot
~/.platformio/penv/bin/python tools/screenshot.py out.png [--screen 1]  # Dev build on the board: the display as a PNG
tools/test.sh                        # Logic tests: slides, merges, motions, spawns, the goal, the end, the save
tools/shots.sh [out_dir]             # The real screens drawn on the PC, one PNG per scripted scene, every theme
```

`tools/test.sh` compiles `src/grid/` and `lib/dotcore`'s `SlotStore.cpp` against `tools/stub/`. **Rerun it after touching `src/grid/`.** `tools/shots.sh` builds the screens against `tools/stub/TFT_eSPI.h` (fonts from `.pio/libdeps`, so it builds the firmware once if that is missing) and plays them with a small bot that presses the real keys; `tools/make_mockups.py` takes the site's `screen.png` from its `06_showcase` scene.

## Hardware

- **All TFT_eSPI setup lives in the repo root's `common.ini` (`[board]`)**; only the GLCD font. The tiles' numbers use our own 3x5 font (`TileArt::glyphs`), scaled to fit.
- **Pins are `const int` at the top of `src/main.cpp`**: right 23, left 26, confirm 27, up 19, down 22, buzzer 32.
- **Buttons debounce at 15 ms.**
- **Backlight** (`TFT_BL`, 21) is PWM on LEDC channel 4 (`Backlight` in `lib/dotcore`), since `tone()` owns channel 0.
- Hold Up + Down while powering on to erase the save; Settings also has a reset.
- **The game menu:** when the site installed the launcher, Settings has a Game menu row (`returnToLauncher()`), and holding Confirm while powering on opens it.

## Controls

The arrows slide every tile; **no key repeats**, so a held arrow never slides twice. A key pressed during an animation lands it first (`BoardView::finish()`), so a fast player never waits. Confirm opens the pause box (Resume, Restart, Quit). The goal and end boxes ignore Confirm for 500 ms, so a player still pressing cannot pick from them unseen.

## Architecture

**No blocking `delay()`.** Elapsed time uses unsigned subtraction (`now - last`).

- **`src/grid/`** is plain C++ with no Arduino or TFT include. `Board` keeps exponents (1 is a 2, 0 an empty cell) in a 5x5 array whatever the size. `slide()` walks each line from the edge the tiles move toward, merging each tile at most once per slide, and records a `Motion` for every tile (standing ones too), the merged cells and the spawned one, which is all the view needs to animate. `MODE_GOALS` is lower on 3x3, where 2048 is out of reach. `Records` (board, best score, best tile and runs per board, and a `SavedRun` per board) is one `SlotStore` blob; adding a field means bumping `RECORDS_VERSION`.
- **`src/ui/TileArt`** draws a cell or tile in the active theme's `TileStyle` (SOFT, GLOW, INK, LCD) on the panel or a sprite; the number's ink is picked by the tile's lightness. **`src/ui/BoardView`** lays the board out per size and plays a slide: each line that moved is rendered onto one band sprite and pushed whole each frame (no flicker), then a final band at the end position, then merged tiles swell into the gap (at most half of it, so neighbours never touch) and the new tile grows in. Shrinking repaints the ring and the cell's corners, except the ring corner facing the board's rounded corner. If the sprite cannot be allocated, a slide just lands. **Whatever the timing, the panel after `finish()` must equal a fresh `drawAll()`**: check any change to the animation against that, on every theme and size.
- **Screens:** Title (the name on tiles that slide in on a sprite strip, Play showing Resume or New, Board, Theme, each board's bests, the controls) ↔ Settings (sound, dimming, game menu, reset). `PlayScreen` is a modal opened from the title; it resumes the board's saved run, and draws the score cards as elements and the board through `BoardView`.
- **Saving:** every accepted slide updates the bests and stores the run, then writes the blob; a run with no moves left is cleared instead, so Play starts afresh. Quit and Menu leave the run saved.
- **Sound** (`SoundManager.h`): short blips of our own. A tick per slide, a dull blip for a slide that moves nothing, a pair of notes per merge climbing a pentatonic scale with the biggest tile made, a fanfare for the goal, a fall for no moves. Quiet keeps merges from 128 up, the goal and the end.

### Colours
**Every colour comes from `src/ui/Theme.h`** as a `Color` slot: the ones `lib/dotui` draws with, then `BOARD`, `CELL`, twelve tiles (`Theme::tile(exp)`, 2 to 2048 and one for all past it), `INK_DARK` and `INK_LIGHT`. Each `ThemeDef` in `Themes.h` also names its tile style.

### Persistence
NVS namespace `dobra`. Settings live under their own key.
