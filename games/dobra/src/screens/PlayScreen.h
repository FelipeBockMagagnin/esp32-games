#ifndef PLAY_SCREEN_H
#define PLAY_SCREEN_H

#include "Screen.h"
#include "Box.h"
#include "Text.h"
#include "../core/ScreenManager.h"
#include "../core/SoundManager.h"
#include "../grid/Board.h"
#include "../grid/Records.h"
#include "../ui/BoardView.h"

// The game, opened as a modal from the title. It picks up the board's run in progress if there
// is one. The arrows slide the tiles, a key pressed mid-animation lands it first, and Confirm
// opens the pause box. The board is drawn straight to the panel; the score cards are elements.
class PlayScreen : public Screen
{
public:
    PlayScreen(TFT_eSPI &tft, Board &board, Records &records, RandomSource random, void (*save)(),
               ScreenManager &screenManager, SoundManager &sound);

    void onEnter(TFT_eSPI &tft) override;
    void onExit() override;
    void update(unsigned long now) override;

    void onUpPress() override;
    void onDownPress() override;
    bool onBackPress() override;
    bool onRightPress() override;
    void onConfirmPress() override;

private:
    enum class State : uint8_t
    {
        PLAYING,
        PAUSED,
        GOAL,   // The goal box, waiting for Keep going
        ENDING, // No moves left: a breath before the box
        OVER
    };

    TFT_eSPI &tft;
    Board &board;
    Records &records;
    RandomSource random;
    void (*save)();
    ScreenManager &screenManager;
    SoundManager &sound;
    BoardView view;

    Box scoreCard;
    Box bestCard;
    Text scoreLabel;
    Text scoreValue;
    Text gainText;
    Text bestLabel;
    Text bestValue;
    Text modeText;
    Text goalText;
    Text movesText;
    Text hintText;

    State state = State::PLAYING;
    bool goalPending = false;
    unsigned long gainAt = 0;
    unsigned long endAt = 0;
    unsigned long boxAt = 0;
    uint8_t choice = 0;
    uint32_t bestBefore = 0;
    bool newBest = false;

    void newGame();
    void beginRun();
    void repaintAll();
    void refreshPanel();
    void tryMove(Dir dir);
    void afterMove();
    void endRun();
    void pause();
    void pick();
    void moveChoice(int8_t delta);
    void drawBox();
    uint8_t optionCount() const { return state == State::PAUSED ? 3 : 2; }
};

#endif // PLAY_SCREEN_H
