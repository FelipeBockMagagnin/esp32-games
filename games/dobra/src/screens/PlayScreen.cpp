#include "PlayScreen.h"
#include "../ui/TileArt.h"

static const int16_t CARD_Y = 5;
static const int16_t CARD_H = 42;
static const int16_t CARD_W = 114;
static const int16_t SCORE_X = 4;
static const int16_t BEST_X = 240 - 4 - CARD_W;
static const int16_t INFO_Y = BoardView::TOP + BoardView::SPAN + 6;
static const int16_t HINT_Y = INFO_Y + 14;

static const int16_t BOX_W = 196;
static const int16_t BOX_H = 132;
static const int16_t BOX_X = (240 - BOX_W) / 2;
static const int16_t BOX_Y = BoardView::TOP + (BoardView::SPAN - BOX_H) / 2;

static const unsigned long GAIN_SHOW_MS = 700;
static const unsigned long END_PAUSE_MS = 700;
// A player still sliding as the board locks up must not pick from the box unseen
static const unsigned long BOX_GUARD_MS = 500;

PlayScreen::PlayScreen(TFT_eSPI &tft, Board &board, Records &records, RandomSource random, void (*save)(),
                       ScreenManager &screenManager, SoundManager &sound)
    : tft(tft),
      board(board),
      records(records),
      random(random),
      save(save),
      screenManager(screenManager),
      sound(sound),
      view(tft, board),
      scoreCard(SCORE_X, CARD_Y, CARD_W, CARD_H, Theme::FRAME_DIM, true, Theme::CARD, true, 6),
      bestCard(BEST_X, CARD_Y, CARD_W, CARD_H, Theme::FRAME_DIM, true, Theme::CARD, true, 6),
      scoreLabel(SCORE_X + 8, CARD_Y + 6, "SCORE", Theme::TEXT_DIM, 1, TL_DATUM),
      scoreValue(SCORE_X + 8, CARD_Y + 19, "0", Theme::TEXT, 2, TL_DATUM),
      gainText(SCORE_X + CARD_W - 7, CARD_Y + 6, "", Theme::GOOD, 1, TR_DATUM),
      bestLabel(BEST_X + 8, CARD_Y + 6, "BEST", Theme::TEXT_DIM, 1, TL_DATUM),
      bestValue(BEST_X + 8, CARD_Y + 19, "0", Theme::GOLD, 2, TL_DATUM),
      modeText(6, INFO_Y, "", Theme::TEXT_2, 1, TL_DATUM),
      goalText(120, INFO_Y, "", Theme::TEXT_2, 1, TC_DATUM),
      movesText(234, INFO_Y, "", Theme::TEXT_2, 1, TR_DATUM),
      hintText(120, HINT_Y, "ARROWS SLIDE   OK PAUSES", Theme::TEXT_DIM, 1, TC_DATUM)
{
    addElement(&scoreCard);
    addElement(&bestCard);
    addElement(&scoreLabel, Theme::CARD);
    addElement(&scoreValue, Theme::CARD);
    addElement(&gainText, Theme::CARD);
    addElement(&bestLabel, Theme::CARD);
    addElement(&bestValue, Theme::CARD);
    addElement(&modeText);
    addElement(&goalText);
    addElement(&movesText);
    addElement(&hintText);
}

void PlayScreen::onEnter(TFT_eSPI &display)
{
    Mode mode = records.mode < MODE_COUNT ? (Mode)records.mode : Mode::CLASSIC;
    if (!resumeRun(records, mode, board) || !board.canMove())
    {
        newGame();
    }
    beginRun();
    Screen::onEnter(display);
    view.drawAll();
}

void PlayScreen::onExit()
{
    view.release();
    Screen::onExit();
}

void PlayScreen::newGame()
{
    Mode mode = records.mode < MODE_COUNT ? (Mode)records.mode : Mode::CLASSIC;
    board.reset(mode, random);
    uint8_t m = (uint8_t)mode;
    if (records.plays[m] < 0xFFFF)
    {
        records.plays[m]++;
    }
    storeRun(records, board);
    save();
}

void PlayScreen::beginRun()
{
    state = State::PLAYING;
    goalPending = false;
    choice = 0;
    newBest = false;
    bestBefore = records.best[(uint8_t)board.mode()];
    gainAt = 0;
    gainText.setText("");
    view.layout();
    char buf[28];
    snprintf(buf, sizeof(buf), "BOARD %s", MODE_NAMES[(uint8_t)board.mode()]);
    modeText.setText(buf);
    snprintf(buf, sizeof(buf), "GOAL %lu", 1UL << MODE_GOALS[(uint8_t)board.mode()]);
    goalText.setText(buf);
    forceRefresh();
    refreshPanel();
}

void PlayScreen::refreshPanel()
{
    char buf[24];
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)board.score());
    scoreValue.setText(buf);
    uint32_t best = records.best[(uint8_t)board.mode()];
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)(best > board.score() ? best : board.score()));
    bestValue.setText(buf);
    snprintf(buf, sizeof(buf), "%lu %s", (unsigned long)board.moves(), board.moves() == 1 ? "MOVE" : "MOVES");
    movesText.setText(buf);
    goalText.setColor(board.reachedGoal() ? Theme::GOLD : Theme::TEXT_2);
}

void PlayScreen::repaintAll()
{
    Screen::repaint(tft);
    view.drawAll();
}

void PlayScreen::tryMove(Dir dir)
{
    if (state != State::PLAYING)
    {
        return;
    }
    view.finish();
    if (!board.slide(dir, random))
    {
        sound.playBump();
        return;
    }
    view.start(dir, millis());
    afterMove();
}

void PlayScreen::afterMove()
{
    uint8_t top = 0;
    for (uint8_t y = 0; y < board.size(); y++)
    {
        for (uint8_t x = 0; x < board.size(); x++)
        {
            if (board.merged(x, y) && board.cell(x, y) > top)
            {
                top = board.cell(x, y);
            }
        }
    }
    if (top > 0)
    {
        sound.playMerge(top);
    }
    else
    {
        sound.playSlide();
    }
    if (board.gained() > 0)
    {
        char buf[12];
        snprintf(buf, sizeof(buf), "+%lu", (unsigned long)board.gained());
        gainText.setText(buf);
        gainAt = millis();
    }

    updateBest(records, board);
    if (board.canMove())
    {
        storeRun(records, board);
    }
    else
    {
        endRun();
    }
    save();
    if (board.justWon() && state == State::PLAYING)
    {
        goalPending = true;
    }
    forceRefresh();
}

// The run is over once nothing can move; it counts for the bests and leaves no run to resume
void PlayScreen::endRun()
{
    ::endRun(records, board.mode());
    newBest = board.score() > bestBefore;
    state = State::ENDING;
    endAt = millis();
}

void PlayScreen::onUpPress()
{
    if (state == State::PLAYING)
    {
        tryMove(Dir::UP);
    }
    else if (state != State::ENDING)
    {
        moveChoice(-1);
    }
}

void PlayScreen::onDownPress()
{
    if (state == State::PLAYING)
    {
        tryMove(Dir::DOWN);
    }
    else if (state != State::ENDING)
    {
        moveChoice(1);
    }
}

bool PlayScreen::onBackPress()
{
    tryMove(Dir::LEFT);
    return true;
}

bool PlayScreen::onRightPress()
{
    tryMove(Dir::RIGHT);
    return true;
}

void PlayScreen::moveChoice(int8_t delta)
{
    choice = (choice + optionCount() + delta) % optionCount();
    sound.playMenu();
    drawBox();
}

void PlayScreen::onConfirmPress()
{
    switch (state)
    {
    case State::PLAYING:
        pause();
        break;
    case State::PAUSED:
        pick();
        break;
    case State::GOAL:
    case State::OVER:
        if (millis() - boxAt >= BOX_GUARD_MS)
        {
            pick();
        }
        break;
    default:
        break;
    }
}

void PlayScreen::pause()
{
    view.finish();
    state = State::PAUSED;
    choice = 0;
    sound.playPause();
    drawBox();
}

void PlayScreen::pick()
{
    sound.playMenu();
    if ((state == State::PAUSED || state == State::GOAL) && choice == 0)
    {
        state = State::PLAYING;
        repaintAll();
        return;
    }
    bool restart = state == State::PAUSED ? choice == 1 : state == State::OVER && choice == 0;
    if (restart)
    {
        if (state == State::PAUSED)
        {
            ::endRun(records, board.mode());
        }
        newGame();
        beginRun();
        repaintAll();
        return;
    }
    screenManager.closeModal();
}

void PlayScreen::update(unsigned long now)
{
    if (state == State::PAUSED || state == State::GOAL || state == State::OVER)
    {
        return;
    }
    bool animating = view.update(now);
    if (gainAt != 0 && now - gainAt >= GAIN_SHOW_MS)
    {
        gainAt = 0;
        gainText.setText("");
    }
    if (refreshDue(now))
    {
        refreshPanel();
    }
    if (animating)
    {
        return;
    }
    if (goalPending)
    {
        goalPending = false;
        state = State::GOAL;
        boxAt = now;
        choice = 0;
        sound.playGoal();
        refreshPanel();
        render(tft);
        drawBox();
        return;
    }
    if (state == State::ENDING && now - endAt >= END_PAUSE_MS)
    {
        state = State::OVER;
        boxAt = now;
        choice = 0;
        if (newBest)
        {
            sound.playRecord();
        }
        else
        {
            sound.playNoMoves();
        }
        refreshPanel();
        render(tft);
        drawBox();
    }
}

void PlayScreen::drawBox()
{
    uint16_t card = Theme::CARD, frame = Theme::FRAME, text = Theme::TEXT, text2 = Theme::TEXT_2;
    tft.fillRoundRect(BOX_X, BOX_Y, BOX_W, BOX_H, 8, card);
    tft.drawRoundRect(BOX_X, BOX_Y, BOX_W, BOX_H, 8, frame);
    tft.drawRoundRect(BOX_X + 1, BOX_Y + 1, BOX_W - 2, BOX_H - 2, 7, frame);
    tft.drawRoundRect(BOX_X + 4, BOX_Y + 4, BOX_W - 8, BOX_H - 8, 5, Theme::FRAME_DIM);

    int16_t cx = BOX_X + BOX_W / 2;
    const char *options[3];
    char line[48];
    int16_t optionsY;
    tft.setTextDatum(TC_DATUM);
    tft.setTextSize(2);
    if (state == State::PAUSED)
    {
        tft.setTextColor(text);
        tft.drawString("PAUSED", cx, BOX_Y + 14);
        tft.setTextSize(1);
        tft.setTextColor(text2);
        snprintf(line, sizeof(line), "BOARD %s  SCORE %lu", MODE_NAMES[(uint8_t)board.mode()],
                 (unsigned long)board.score());
        tft.drawString(line, cx, BOX_Y + 34);
        options[0] = "RESUME";
        options[1] = "RESTART";
        options[2] = "QUIT";
        optionsY = BOX_Y + 52;
    }
    else if (state == State::GOAL)
    {
        tft.setTextColor(Theme::GOLD);
        tft.drawString("GOAL!", cx, BOX_Y + 14);
        tft.setTextSize(1);
        tft.setTextColor(text2);
        snprintf(line, sizeof(line), "YOU MADE A %lu TILE", 1UL << MODE_GOALS[(uint8_t)board.mode()]);
        tft.drawString(line, cx, BOX_Y + 36);
        snprintf(line, sizeof(line), "SCORE %lu IN %lu %s", (unsigned long)board.score(),
                 (unsigned long)board.moves(), board.moves() == 1 ? "MOVE" : "MOVES");
        tft.drawString(line, cx, BOX_Y + 48);
        options[0] = "KEEP GOING";
        options[1] = "MENU";
        optionsY = BOX_Y + 74;
    }
    else
    {
        tft.setTextColor(Theme::BAD);
        tft.drawString("NO MOVES", cx, BOX_Y + 14);
        tft.setTextSize(1);
        tft.setTextColor(text2);
        snprintf(line, sizeof(line), "SCORE %lu", (unsigned long)board.score());
        tft.drawString(line, cx, BOX_Y + 36);
        if (newBest)
        {
            tft.setTextColor(Theme::GOLD);
            tft.drawString("NEW BEST!", cx, BOX_Y + 48);
            tft.setTextColor(text2);
        }
        else
        {
            snprintf(line, sizeof(line), "BEST %lu", (unsigned long)records.best[(uint8_t)board.mode()]);
            tft.drawString(line, cx, BOX_Y + 48);
        }
        snprintf(line, sizeof(line), "TOP TILE %lu  %lu %s", 1UL << board.highest(),
                 (unsigned long)board.moves(), board.moves() == 1 ? "MOVE" : "MOVES");
        tft.drawString(line, cx, BOX_Y + 60);
        options[0] = "AGAIN";
        options[1] = "MENU";
        optionsY = BOX_Y + 80;
    }

    tft.setTextSize(2);
    tft.setTextDatum(TL_DATUM);
    for (uint8_t i = 0; i < optionCount(); i++)
    {
        int16_t y = optionsY + i * 22;
        tft.setTextColor(i == choice ? (uint16_t)Theme::SELECT : text);
        tft.drawString(options[i], BOX_X + 46, y);
        if (i == choice)
        {
            tft.fillTriangle(BOX_X + 28, y, BOX_X + 28, y + 13, BOX_X + 35, y + 6, Theme::SELECT);
        }
    }
}
