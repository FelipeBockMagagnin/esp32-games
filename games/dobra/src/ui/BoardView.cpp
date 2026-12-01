#include "BoardView.h"
#include "Theme.h"
#include "TileArt.h"

static const unsigned long SLIDE_MS = 90;
static const unsigned long POP_STEP_MS = 30;
// Merged tiles swell into the gap and back; a new tile grows in from small, in percent
static const int8_t POP_GROW[] = {2, 3, 1, 0};
static const uint8_t SPAWN_SIZE[] = {30, 60, 85, 100};
static const uint8_t POP_STEPS = sizeof(POP_GROW);

BoardView::BoardView(TFT_eSPI &tft, const Board &board) : tft(tft), board(board), band(&tft) {}

void BoardView::layout()
{
    n = board.size();
    gap = n <= 3 ? 6 : n == 4 ? 5 : 4;
    tile = (SPAN - (n + 1) * gap) / n;
    width = n * tile + (n + 1) * gap;
    x0 = (240 - width) / 2;
    y0 = TOP;
}

// Two neighbours swelling together still leave the gap between them
int16_t BoardView::swell(uint8_t step) const
{
    return POP_GROW[step] < gap / 2 ? POP_GROW[step] : gap / 2;
}

int16_t BoardView::boardRadius() const
{
    return TileArt::radius(tile) > 0 ? gap + 2 : 0;
}

void BoardView::drawAll()
{
    phase = Phase::IDLE;
    if (boardRadius() > 0)
    {
        tft.fillRoundRect(x0, y0, width, width, boardRadius(), Theme::BOARD);
    }
    else
    {
        tft.fillRect(x0, y0, width, width, Theme::BOARD);
    }
    for (uint8_t y = 0; y < n; y++)
    {
        for (uint8_t x = 0; x < n; x++)
        {
            drawCell(x, y);
        }
    }
}

void BoardView::drawCell(uint8_t x, uint8_t y)
{
    TileArt::tile(tft, cellX(x), cellY(y), tile, board.cell(x, y));
}

void BoardView::drawSized(uint8_t x, uint8_t y, int16_t grow)
{
    TileArt::tile(tft, cellX(x) - grow, cellY(y) - grow, tile + 2 * grow, board.cell(x, y));
}

void BoardView::clearRing(uint8_t x, uint8_t y, int16_t grow)
{
    if (grow <= 0)
    {
        return;
    }
    int16_t cx = cellX(x), cy = cellY(y);
    uint16_t bg = Theme::BOARD;
    tft.fillRect(cx, cy - grow, tile, grow, bg);
    tft.fillRect(cx, cy + tile, tile, grow, bg);
    tft.fillRect(cx - grow, cy, grow, tile, bg);
    tft.fillRect(cx + tile, cy, grow, tile, bg);
    // The ring's corners, but never the one past the board's own rounded corner
    bool rounded = boardRadius() > 0;
    for (uint8_t corner = 0; corner < 4; corner++)
    {
        bool right = corner & 1, low = corner & 2;
        if (rounded && (right ? x == n - 1 : x == 0) && (low ? y == n - 1 : y == 0))
        {
            continue;
        }
        tft.fillRect(right ? cx + tile : cx - grow, low ? cy + tile : cy - grow, grow, grow, bg);
    }
    // The swollen tile also filled this cell's corners, which the tile's own rounding leaves bare
    int16_t r = TileArt::radius(tile);
    if (r > 0)
    {
        tft.fillRect(cx, cy, r, r, bg);
        tft.fillRect(cx + tile - r, cy, r, r, bg);
        tft.fillRect(cx, cy + tile - r, r, r, bg);
        tft.fillRect(cx + tile - r, cy + tile - r, r, r, bg);
    }
}

bool BoardView::prepareBand()
{
    int16_t w = horizontal() ? width - 2 * gap : tile;
    int16_t h = horizontal() ? tile : width - 2 * gap;
    if (bandReady && w == bandW && h == bandH)
    {
        return true;
    }
    release();
    bandReady = band.createSprite(w, h) != nullptr;
    if (bandReady)
    {
        bandW = w;
        bandH = h;
    }
    return bandReady;
}

void BoardView::release()
{
    if (bandReady)
    {
        band.deleteSprite();
        bandReady = false;
    }
}

void BoardView::start(Dir d, unsigned long now)
{
    finish();
    dir = d;
    lines = 0;
    for (uint8_t i = 0; i < board.motionCount(); i++)
    {
        const Motion &m = board.motion(i);
        if (m.fromX != m.toX || m.fromY != m.toY)
        {
            lines |= 1 << (horizontal() ? m.fromY : m.fromX);
        }
    }
    startedAt = now;
    popStep = 0;
    if (prepareBand())
    {
        phase = Phase::SLIDE;
        drawBands(0);
    }
    else
    {
        drawLinesFinal(false);
        phase = Phase::POP;
    }
}

void BoardView::drawBands(uint16_t progress)
{
    // Eases out, so tiles land softly
    uint32_t left = 1024 - progress;
    int32_t eased = 1024 - (int32_t)(left * left / 1024);
    int16_t step = tile + gap;
    uint16_t boardColor = Theme::BOARD;
    for (uint8_t line = 0; line < n; line++)
    {
        if (!(lines & (1 << line)))
        {
            continue;
        }
        band.fillSprite(boardColor);
        for (uint8_t k = 0; k < n; k++)
        {
            int16_t along = k * step;
            TileArt::cell(band, horizontal() ? along : 0, horizontal() ? 0 : along, tile);
        }
        for (uint8_t i = 0; i < board.motionCount(); i++)
        {
            const Motion &m = board.motion(i);
            if ((horizontal() ? m.fromY : m.fromX) != line)
            {
                continue;
            }
            int16_t from = (horizontal() ? m.fromX : m.fromY) * step;
            int16_t to = (horizontal() ? m.toX : m.toY) * step;
            int16_t at = from + (int16_t)((to - from) * eased / 1024);
            TileArt::tile(band, horizontal() ? at : 0, horizontal() ? 0 : at, tile, m.exp);
        }
        if (horizontal())
        {
            band.pushSprite(x0 + gap, cellY(line));
        }
        else
        {
            band.pushSprite(cellX(line), y0 + gap);
        }
    }
}

void BoardView::drawLinesFinal(bool withSpawn)
{
    for (uint8_t line = 0; line < n; line++)
    {
        if (!(lines & (1 << line)))
        {
            continue;
        }
        for (uint8_t k = 0; k < n; k++)
        {
            uint8_t x = horizontal() ? k : line;
            uint8_t y = horizontal() ? line : k;
            bool isSpawn = board.hasSpawn() && board.spawnX() == x && board.spawnY() == y;
            if (isSpawn && !withSpawn)
            {
                TileArt::cell(tft, cellX(x), cellY(y), tile);
            }
            else
            {
                drawCell(x, y);
            }
        }
    }
    if (withSpawn && board.hasSpawn())
    {
        drawCell(board.spawnX(), board.spawnY());
    }
}

bool BoardView::update(unsigned long now)
{
    if (phase == Phase::SLIDE)
    {
        unsigned long t = now - startedAt;
        if (t < SLIDE_MS)
        {
            drawBands((uint16_t)(t * 1024 / SLIDE_MS));
            return true;
        }
        drawBands(1024);
        drawLinesFinal(false);
        phase = Phase::POP;
        popStep = 0;
        startedAt = now - POP_STEP_MS;
    }
    if (phase != Phase::POP)
    {
        return false;
    }
    if (now - startedAt < POP_STEP_MS)
    {
        return true;
    }
    startedAt = now;
    int16_t before = popStep > 0 ? swell(popStep - 1) : 0;
    int16_t grow = swell(popStep);
    for (uint8_t y = 0; y < n; y++)
    {
        for (uint8_t x = 0; x < n; x++)
        {
            if (board.merged(x, y))
            {
                if (grow < before)
                {
                    clearRing(x, y, before);
                }
                drawSized(x, y, grow);
            }
        }
    }
    if (board.hasSpawn())
    {
        int16_t size = tile * SPAWN_SIZE[popStep] / 100;
        int16_t inset = (tile - size) / 2;
        uint8_t sx = board.spawnX(), sy = board.spawnY();
        if (size < tile)
        {
            TileArt::tile(tft, cellX(sx) + inset, cellY(sy) + inset, size, board.cell(sx, sy), "");
        }
        else
        {
            drawCell(sx, sy);
        }
    }
    if (++popStep >= POP_STEPS)
    {
        phase = Phase::IDLE;
        return false;
    }
    return true;
}

void BoardView::finish()
{
    if (phase == Phase::IDLE)
    {
        return;
    }
    if (phase == Phase::SLIDE)
    {
        drawBands(1024);
    }
    if (phase == Phase::POP && popStep > 0)
    {
        int16_t grow = swell(popStep - 1);
        for (uint8_t y = 0; y < n; y++)
        {
            for (uint8_t x = 0; x < n; x++)
            {
                if (board.merged(x, y))
                {
                    clearRing(x, y, grow);
                }
            }
        }
    }
    drawLinesFinal(true);
    for (uint8_t y = 0; y < n; y++)
    {
        for (uint8_t x = 0; x < n; x++)
        {
            if (board.merged(x, y))
            {
                drawCell(x, y);
            }
        }
    }
    phase = Phase::IDLE;
}
