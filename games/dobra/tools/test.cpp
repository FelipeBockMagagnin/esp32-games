// Logic tests on the PC: sliding and merging, the motions the screen animates, spawning, the goal,
// the end of a run and the saved records. Build and run with tools/test.sh.
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../src/grid/Board.h"
#include "../src/grid/Records.h"
#include <Preferences.h>

static uint32_t state = 0x12345678u;
static uint32_t xorshift()
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}
static uint32_t zero() { return 0; }

static Board board;

static void setRow(uint8_t y, const uint8_t *exps)
{
    for (uint8_t x = 0; x < board.size(); x++)
    {
        board.setCell(x, y, exps[x]);
    }
}

static void empty(Mode mode)
{
    board.restore(mode, nullptr, 0, 0, false);
}

static int tiles()
{
    int count = 0;
    for (uint8_t y = 0; y < board.size(); y++)
    {
        for (uint8_t x = 0; x < board.size(); x++)
        {
            count += board.cell(x, y) != 0;
        }
    }
    return count;
}

static void startsWithTwoSmallTiles()
{
    for (uint8_t m = 0; m < MODE_COUNT; m++)
    {
        board.reset((Mode)m, xorshift);
        assert(board.size() == MODE_SIZES[m]);
        assert(tiles() == 2);
        assert(board.score() == 0 && board.moves() == 0);
        assert(board.highest() <= 2);
        assert(!board.hasSpawn());
    }
}

static void mergesEachTileOncePerSlide()
{
    empty(Mode::CLASSIC);
    const uint8_t four[] = {1, 1, 1, 1};
    setRow(0, four);
    assert(board.slide(Dir::LEFT, zero));
    assert(board.cell(0, 0) == 2 && board.cell(1, 0) == 2);
    assert(board.score() == 8 && board.gained() == 8);
    assert(board.merged(0, 0) && board.merged(1, 0) && !board.merged(2, 0));

    empty(Mode::CLASSIC);
    const uint8_t chain[] = {2, 2, 3, 0};
    setRow(0, chain);
    assert(board.slide(Dir::LEFT, zero));
    assert(board.cell(0, 0) == 3 && board.cell(1, 0) == 3);
    assert(board.gained() == 8);

    empty(Mode::CLASSIC);
    const uint8_t three[] = {1, 1, 1, 0};
    setRow(0, three);
    assert(board.slide(Dir::RIGHT, zero));
    assert(board.cell(3, 0) == 2 && board.cell(2, 0) == 1);
    assert(board.merged(3, 0) && !board.merged(2, 0));
}

static void slidesEveryWay()
{
    empty(Mode::BIG);
    board.setCell(2, 2, 3);
    assert(board.slide(Dir::UP, zero));
    assert(board.cell(2, 0) == 3);
    empty(Mode::BIG);
    board.setCell(2, 2, 3);
    assert(board.slide(Dir::DOWN, zero));
    assert(board.cell(2, 4) == 3);
    empty(Mode::BIG);
    board.setCell(2, 2, 3);
    assert(board.slide(Dir::RIGHT, zero));
    assert(board.cell(4, 2) == 3);
    empty(Mode::SMALL);
    board.setCell(0, 0, 1);
    board.setCell(0, 2, 1);
    assert(board.slide(Dir::DOWN, zero));
    assert(board.cell(0, 2) == 2 && board.merged(0, 2));
}

static void refusesASlideThatMovesNothing()
{
    empty(Mode::CLASSIC);
    const uint8_t packed[] = {1, 2, 3, 4};
    setRow(3, packed);
    assert(!board.slide(Dir::LEFT, xorshift));
    assert(!board.slide(Dir::DOWN, xorshift));
    assert(board.moves() == 0 && tiles() == 4);
    assert(board.motionCount() == 0 && !board.hasSpawn());
    assert(board.slide(Dir::UP, xorshift));
    assert(board.moves() == 1 && tiles() == 5);
}

static void describesEveryTilesPath()
{
    empty(Mode::CLASSIC);
    const uint8_t row[] = {0, 1, 0, 1};
    setRow(1, row);
    board.setCell(0, 2, 4);
    assert(board.slide(Dir::LEFT, zero));
    assert(board.motionCount() == 3);
    bool sawFar = false, sawStanding = false;
    for (uint8_t i = 0; i < board.motionCount(); i++)
    {
        const Motion &m = board.motion(i);
        assert(m.fromY == m.toY);
        if (m.fromX == 3 && m.fromY == 1)
        {
            sawFar = m.toX == 0 && m.exp == 1;
        }
        if (m.fromY == 2)
        {
            sawStanding = m.fromX == 0 && m.toX == 0 && m.exp == 4;
        }
    }
    assert(sawFar && sawStanding);
    assert(board.merged(0, 1));
    assert(board.hasSpawn());
    assert(board.cell(board.spawnX(), board.spawnY()) == 2);
}

static void spawnsTwosMostlyAndFoursSometimes()
{
    int twos = 0, fours = 0;
    for (int i = 0; i < 2000; i++)
    {
        empty(Mode::CLASSIC);
        assert(board.spawn(xorshift));
        uint8_t e = board.cell(board.spawnX(), board.spawnY());
        twos += e == 1;
        fours += e == 2;
    }
    assert(twos + fours == 2000);
    assert(fours > 120 && fours < 300);
}

static void announcesTheGoalOnce()
{
    empty(Mode::SMALL);
    board.setCell(0, 0, MODE_GOALS[0] - 1);
    board.setCell(1, 0, MODE_GOALS[0] - 1);
    assert(board.slide(Dir::LEFT, zero));
    assert(board.justWon() && board.reachedGoal());
    assert(board.slide(Dir::RIGHT, zero));
    assert(!board.justWon() && board.reachedGoal());
}

static void endsWhenNothingCanMove()
{
    empty(Mode::SMALL);
    const uint8_t a[] = {1, 2, 1}, b[] = {2, 1, 2};
    setRow(0, a);
    setRow(1, b);
    setRow(2, a);
    assert(!board.canMove());
    board.setCell(1, 1, 2);
    assert(board.canMove());
    board.setCell(1, 1, 0);
    assert(board.canMove());
}

static void playsLongRunsToTheEnd()
{
    for (uint8_t m = 0; m < MODE_COUNT; m++)
    {
        board.reset((Mode)m, xorshift);
        uint32_t lastScore = 0;
        for (int step = 0; step < 100000 && board.canMove(); step++)
        {
            Dir order[] = {Dir::DOWN, Dir::LEFT, Dir::RIGHT, Dir::UP};
            bool any = false;
            for (Dir d : order)
            {
                if (board.slide(d, xorshift))
                {
                    any = true;
                    break;
                }
            }
            assert(any);
            assert(board.score() >= lastScore);
            lastScore = board.score();
        }
        assert(!board.canMove());
        printf("  %s: %u moves, %u points, best tile %u\n", MODE_NAMES[m], (unsigned)board.moves(),
               (unsigned)board.score(), 1u << board.highest());
    }
}

static void keepsRecordsAndRunsAcrossARestart()
{
    Preferences::store.clear();
    SlotStore store("dobra");
    Records records, loaded;
    defaultRecords(records);
    assert(records.mode == (uint8_t)Mode::CLASSIC);
    assert(!readRecords(store, loaded));

    board.reset(Mode::BIG, xorshift);
    for (int i = 0; i < 30; i++)
    {
        board.slide((Dir)(i % 4), xorshift);
    }
    storeRun(records, board);
    assert(updateBest(records, board));
    assert(!updateBest(records, board));
    records.plays[2] = 7;
    assert(writeRecords(store, records));

    defaultRecords(loaded);
    SlotStore again("dobra");
    assert(readRecords(again, loaded));
    assert(loaded.best[2] == board.score() && loaded.bestTile[2] == board.highest());
    assert(loaded.plays[2] == 7);

    Board copy;
    assert(!resumeRun(loaded, Mode::CLASSIC, copy));
    assert(resumeRun(loaded, Mode::BIG, copy));
    assert(copy.size() == 5 && copy.score() == board.score() && copy.moves() == board.moves());
    for (uint8_t y = 0; y < 5; y++)
    {
        for (uint8_t x = 0; x < 5; x++)
        {
            assert(copy.cell(x, y) == board.cell(x, y));
        }
    }
    endRun(loaded, Mode::BIG);
    assert(!resumeRun(loaded, Mode::BIG, copy));
}

int main()
{
    startsWithTwoSmallTiles();
    mergesEachTileOncePerSlide();
    slidesEveryWay();
    refusesASlideThatMovesNothing();
    describesEveryTilesPath();
    spawnsTwosMostlyAndFoursSometimes();
    announcesTheGoalOnce();
    endsWhenNothingCanMove();
    playsLongRunsToTheEnd();
    keepsRecordsAndRunsAcrossARestart();
    printf("All tests passed\n");
    return 0;
}
