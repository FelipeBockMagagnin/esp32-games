#ifndef GRID_BOARD_H
#define GRID_BOARD_H

#include <stdint.h>

typedef uint32_t (*RandomSource)();

static const uint8_t MAX_SIZE = 5;
static const uint8_t MAX_CELLS = MAX_SIZE * MAX_SIZE;

enum class Mode : uint8_t
{
    SMALL,
    CLASSIC,
    BIG,
    COUNT
};
static const uint8_t MODE_COUNT = (uint8_t)Mode::COUNT;
extern const char *const MODE_NAMES[MODE_COUNT];
extern const uint8_t MODE_SIZES[MODE_COUNT];
// The tile that wins each board, as a power of two
extern const uint8_t MODE_GOALS[MODE_COUNT];

enum class Dir : uint8_t
{
    UP,
    DOWN,
    LEFT,
    RIGHT
};

// Where one tile went in the last slide: every tile on the board has one, standing ones too
struct Motion
{
    uint8_t fromX, fromY, toX, toY;
    uint8_t exp; // Before the slide
};

// The tiles themselves are powers of two, kept as the exponent: 1 is a 2, 0 an empty cell
class Board
{
public:
    void reset(Mode mode, RandomSource random);

    // False, changing nothing, when no tile can move that way. Otherwise the tiles slide and
    // merge, and one new tile appears; motions(), merged() and spawned() describe it.
    bool slide(Dir dir, RandomSource random);
    bool canMove() const;

    Mode mode() const { return gameMode; }
    uint8_t size() const { return n; }
    uint8_t cell(uint8_t x, uint8_t y) const { return cells[y * MAX_SIZE + x]; }
    void setCell(uint8_t x, uint8_t y, uint8_t exp) { cells[y * MAX_SIZE + x] = exp; }
    uint8_t highest() const;

    uint32_t score() const { return points; }
    uint32_t moves() const { return moveCount; }
    // The last slide's points
    uint32_t gained() const { return lastGain; }

    // The goal was reached on the last slide, for the first time this run
    bool justWon() const { return wonNow; }
    bool reachedGoal() const { return goalReached; }

    uint8_t motionCount() const { return motionTotal; }
    const Motion &motion(uint8_t i) const { return motionList[i]; }
    bool merged(uint8_t x, uint8_t y) const { return (mergedMask >> (y * MAX_SIZE + x)) & 1; }
    bool hasSpawn() const { return spawnIndex < MAX_CELLS; }
    uint8_t spawnX() const { return spawnIndex % MAX_SIZE; }
    uint8_t spawnY() const { return spawnIndex / MAX_SIZE; }

    // For a saved run and the tests
    void restore(Mode mode, const uint8_t *saved, uint32_t score, uint32_t moves, bool goal);
    void copyCells(uint8_t *out) const;
    // Places a tile in a random empty cell: a 2 nine times in ten, else a 4
    bool spawn(RandomSource random);

private:
    Mode gameMode = Mode::CLASSIC;
    uint8_t n = 4;
    uint8_t cells[MAX_CELLS] = {};
    uint32_t points = 0;
    uint32_t moveCount = 0;
    uint32_t lastGain = 0;
    bool goalReached = false;
    bool wonNow = false;

    Motion motionList[MAX_CELLS];
    uint8_t motionTotal = 0;
    uint32_t mergedMask = 0;
    uint8_t spawnIndex = MAX_CELLS;

    void clearLastSlide();
};

#endif // GRID_BOARD_H
