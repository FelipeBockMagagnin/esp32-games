#ifndef UI_BOARD_VIEW_H
#define UI_BOARD_VIEW_H

#include <TFT_eSPI.h>
#include "../grid/Board.h"

// Draws the board straight to the panel and plays a slide: the lines that moved are rendered a
// band at a time on a sprite and pushed whole, so a tile in flight never flickers. Then merged
// tiles swell and the new tile grows in. Without the sprite's memory a slide simply lands.
class BoardView
{
public:
    static const int16_t TOP = 54;
    static const int16_t SPAN = 236;

    BoardView(TFT_eSPI &tft, const Board &board);

    void layout();
    void drawAll();
    int16_t bottom() const { return y0 + width; }

    // After a slide the board accepted
    void start(Dir dir, unsigned long now);
    // True while it still animates
    bool update(unsigned long now);
    // Lands the animation at once, for the next key
    void finish();
    bool busy() const { return phase != Phase::IDLE; }

    // Frees the band's memory, for when the board leaves the screen
    void release();

private:
    enum class Phase : uint8_t
    {
        IDLE,
        SLIDE,
        POP
    };

    TFT_eSPI &tft;
    const Board &board;
    TFT_eSprite band;
    int16_t bandW = 0, bandH = 0;
    bool bandReady = false;

    uint8_t n = 4;
    int16_t gap = 5, tile = 52, width = 233;
    int16_t x0 = 0, y0 = TOP;

    Phase phase = Phase::IDLE;
    Dir dir = Dir::LEFT;
    uint8_t lines = 0; // A bit per row or column that moved
    unsigned long startedAt = 0;
    uint8_t popStep = 0;

    int16_t cellX(uint8_t x) const { return x0 + gap + x * (tile + gap); }
    int16_t cellY(uint8_t y) const { return y0 + gap + y * (tile + gap); }
    int16_t boardRadius() const;
    int16_t swell(uint8_t step) const;
    bool horizontal() const { return dir == Dir::LEFT || dir == Dir::RIGHT; }

    bool prepareBand();
    void drawBands(uint16_t progress); // 0 to 1024
    void drawLinesFinal(bool withSpawn);
    void drawCell(uint8_t x, uint8_t y);
    void drawSized(uint8_t x, uint8_t y, int16_t grow);
    void clearRing(uint8_t x, uint8_t y, int16_t grow);
};

#endif // UI_BOARD_VIEW_H
