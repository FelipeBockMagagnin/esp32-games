#include "Records.h"
#include <string.h>

static_assert(sizeof(Records) <= SlotStore::MAX_SIZE, "Records must fit one SlotStore record");

void defaultRecords(Records &records)
{
    memset(&records, 0, sizeof(records));
    records.version = RECORDS_VERSION;
    records.mode = (uint8_t)Mode::CLASSIC;
}

bool writeRecords(SlotStore &store, const Records &records)
{
    Records blob = records;
    blob.version = RECORDS_VERSION;
    blob.pad = 0;
    blob.pad2 = 0;
    for (SavedRun &run : blob.runs)
    {
        run.pad = 0;
    }
    return store.save(&blob, sizeof(blob));
}

bool readRecords(SlotStore &store, Records &records)
{
    Records blob;
    if (!store.load(&blob, sizeof(blob)) || blob.version != RECORDS_VERSION)
    {
        return false;
    }
    if (blob.mode >= MODE_COUNT)
    {
        blob.mode = (uint8_t)Mode::CLASSIC;
    }
    records = blob;
    return true;
}

void storeRun(Records &records, const Board &board)
{
    SavedRun &run = records.runs[(uint8_t)board.mode()];
    board.copyCells(run.cells);
    run.active = 1;
    run.goal = board.reachedGoal();
    run.score = board.score();
    run.moves = board.moves();
}

void endRun(Records &records, Mode mode)
{
    memset(&records.runs[(uint8_t)mode], 0, sizeof(SavedRun));
}

bool resumeRun(const Records &records, Mode mode, Board &board)
{
    const SavedRun &run = records.runs[(uint8_t)mode];
    if (!run.active)
    {
        return false;
    }
    board.restore(mode, run.cells, run.score, run.moves, run.goal);
    return board.highest() > 0;
}

bool updateBest(Records &records, const Board &board)
{
    uint8_t m = (uint8_t)board.mode();
    if (board.highest() > records.bestTile[m])
    {
        records.bestTile[m] = board.highest();
    }
    if (board.score() > records.best[m])
    {
        records.best[m] = board.score();
        return true;
    }
    return false;
}
