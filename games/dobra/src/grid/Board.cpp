#include "Board.h"
#include <string.h>

const char *const MODE_NAMES[MODE_COUNT] = {"3x3", "4x4", "5x5"};
const uint8_t MODE_SIZES[MODE_COUNT] = {3, 4, 5};
// 3x3 tops out around 512 even played well, so its goal sits lower
const uint8_t MODE_GOALS[MODE_COUNT] = {8, 11, 12};

void Board::clearLastSlide()
{
    motionTotal = 0;
    mergedMask = 0;
    spawnIndex = MAX_CELLS;
    lastGain = 0;
    wonNow = false;
}

void Board::reset(Mode mode, RandomSource random)
{
    restore(mode, nullptr, 0, 0, false);
    spawn(random);
    spawn(random);
    spawnIndex = MAX_CELLS;
}

void Board::restore(Mode mode, const uint8_t *saved, uint32_t score, uint32_t moves, bool goal)
{
    gameMode = (uint8_t)mode < MODE_COUNT ? mode : Mode::CLASSIC;
    n = MODE_SIZES[(uint8_t)gameMode];
    memset(cells, 0, sizeof(cells));
    if (saved != nullptr)
    {
        for (uint8_t y = 0; y < n; y++)
        {
            for (uint8_t x = 0; x < n; x++)
            {
                uint8_t e = saved[y * MAX_SIZE + x];
                cells[y * MAX_SIZE + x] = e <= 20 ? e : 0;
            }
        }
    }
    points = score;
    moveCount = moves;
    goalReached = goal;
    clearLastSlide();
}

void Board::copyCells(uint8_t *out) const
{
    memcpy(out, cells, MAX_CELLS);
}

uint8_t Board::highest() const
{
    uint8_t top = 0;
    for (uint8_t i = 0; i < MAX_CELLS; i++)
    {
        top = cells[i] > top ? cells[i] : top;
    }
    return top;
}

bool Board::spawn(RandomSource random)
{
    uint8_t empty[MAX_CELLS];
    uint8_t count = 0;
    for (uint8_t y = 0; y < n; y++)
    {
        for (uint8_t x = 0; x < n; x++)
        {
            if (cells[y * MAX_SIZE + x] == 0)
            {
                empty[count++] = y * MAX_SIZE + x;
            }
        }
    }
    if (count == 0)
    {
        return false;
    }
    spawnIndex = empty[random() % count];
    cells[spawnIndex] = random() % 10 == 0 ? 2 : 1;
    return true;
}

bool Board::slide(Dir dir, RandomSource random)
{
    clearLastSlide();
    bool moved = false;
    uint8_t before[MAX_CELLS];
    memcpy(before, cells, sizeof(cells));

    for (uint8_t line = 0; line < n; line++)
    {
        // Walks the line from the edge the tiles slide toward
        uint8_t index[MAX_SIZE];
        for (uint8_t k = 0; k < n; k++)
        {
            uint8_t far = n - 1 - k;
            switch (dir)
            {
            case Dir::LEFT:
                index[k] = line * MAX_SIZE + k;
                break;
            case Dir::RIGHT:
                index[k] = line * MAX_SIZE + far;
                break;
            case Dir::UP:
                index[k] = k * MAX_SIZE + line;
                break;
            case Dir::DOWN:
                index[k] = far * MAX_SIZE + line;
                break;
            }
        }

        uint8_t out[MAX_SIZE] = {};
        bool fused[MAX_SIZE] = {};
        uint8_t filled = 0;
        for (uint8_t k = 0; k < n; k++)
        {
            uint8_t e = before[index[k]];
            if (e == 0)
            {
                continue;
            }
            uint8_t to;
            if (filled > 0 && out[filled - 1] == e && !fused[filled - 1])
            {
                to = filled - 1;
                out[to] = e + 1;
                fused[to] = true;
                lastGain += 1UL << (e + 1);
                mergedMask |= 1UL << index[to];
            }
            else
            {
                to = filled++;
                out[to] = e;
            }
            moved |= to != k;
            Motion &m = motionList[motionTotal++];
            m.fromX = index[k] % MAX_SIZE;
            m.fromY = index[k] / MAX_SIZE;
            m.toX = index[to] % MAX_SIZE;
            m.toY = index[to] / MAX_SIZE;
            m.exp = e;
        }
        for (uint8_t k = 0; k < n; k++)
        {
            cells[index[k]] = out[k];
        }
    }

    if (!moved)
    {
        memcpy(cells, before, sizeof(cells));
        clearLastSlide();
        return false;
    }
    points += lastGain;
    moveCount++;
    if (!goalReached && highest() >= MODE_GOALS[(uint8_t)gameMode])
    {
        goalReached = true;
        wonNow = true;
    }
    spawn(random);
    return true;
}

bool Board::canMove() const
{
    for (uint8_t y = 0; y < n; y++)
    {
        for (uint8_t x = 0; x < n; x++)
        {
            uint8_t e = cell(x, y);
            if (e == 0 || (x + 1 < n && cell(x + 1, y) == e) || (y + 1 < n && cell(x, y + 1) == e))
            {
                return true;
            }
        }
    }
    return false;
}
