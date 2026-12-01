#ifndef GRID_RECORDS_H
#define GRID_RECORDS_H

#include "Board.h"
#include "SlotStore.h"

// A run left on the board, to pick up from the title
struct SavedRun
{
    uint8_t cells[MAX_CELLS];
    uint8_t active;
    uint8_t goal; // The goal was reached already, so it is not announced again
    uint8_t pad;
    uint32_t score;
    uint32_t moves;
};

// The chosen board and, per board, the best score, the best tile, the runs played and the run
// in progress. A raw blob of primitives: adding a field means bumping RECORDS_VERSION, and a
// mismatched record is dropped.
static const uint16_t RECORDS_VERSION = 1;

struct Records
{
    uint16_t version;
    uint8_t mode;
    uint8_t pad;
    uint32_t best[MODE_COUNT];
    uint16_t plays[MODE_COUNT];
    uint8_t bestTile[MODE_COUNT];
    uint8_t pad2;
    SavedRun runs[MODE_COUNT];
};

void defaultRecords(Records &records);
bool writeRecords(SlotStore &store, const Records &records);
// False, leaving `records` alone, when there is no record or it is from another version
bool readRecords(SlotStore &store, Records &records);

void storeRun(Records &records, const Board &board);
void endRun(Records &records, Mode mode);
// False when the mode has no run in progress
bool resumeRun(const Records &records, Mode mode, Board &board);

// Raises the mode's best score and best tile to the board's; true when the score went up
bool updateBest(Records &records, const Board &board);

#endif // GRID_RECORDS_H
