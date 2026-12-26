// CGameLoop (libfmk.so, arm64): the game itself, a frame at a time: what comes after what, and drawing it.
#pragma once
#include "Game/CFruitAI.h"
#include "Game/CGameLayoutCommon.h"
#include "Game/CGameSettings.h"
#include "Game/CGhostAI.h"
#include "Game/CMaze.h"

class CGameLoop
{
public:
    // what the game is doing. A state that waits for a task ends when TASK_NEXT_STATE is due, and the next number follows.
    enum {
        STATE_NEW_GAME = 0x01,      // then waits, with "ready"
        STATE_PLAYING = 0x03,
        STATE_DEAD = 0x04,          // a life is lost
        STATE_GAME_OVER = 0x05,     // waits
        STATE_ENDED = 0x06,
        STATE_NEW_LIFE = 0x09,      // then waits, with "ready"
        STATE_NEXT_LIFE = 0x0b,
        STATE_CLEARED = 0x0c,       // then waits, and the maze blinks four times
        STATE_FIRST_BLINK = 0x0e,   // from here to the last, by 4: the other colours, a wait, the normal colours, a wait
        STATE_LAST_BLINK = 0x1a,
        STATE_CUTSCENE = 0x1e,
        STATE_NEXT_STAGE = 0x20,
        STATE_NEW_STAGE = 0x21,     // then waits, with "ready"
        STATE_START_PLAYING = 0x23
    };

    enum {
        TASK_NEXT_STATE = 0,
        TASK_HIDE_FRUIT_SCORE = 2,
        TASK_HIDE_READY = 4,
        TASK_HIDE_PLAYER = 5,
        TASK_HIDE_LIFE = 7,         // the one that is played
        TASK_SHOW_CHARACTERS = 8,
        TASK_NEXT_KILL_PHASE = 9
    };

    // what is drawn, in CGameSettings::m_uPaint
    enum {
        PAINT_MAZE = 0x1,
        PAINT_HIGH_SCORE = 0x2,
        PAINT_SCORE = 0x4,
        PAINT_ROUND = 0x8,                  // the fruits of the stages
        PAINT_FRUIT_SCORE = 0x80,
        PAINT_READY = 0x100,
        PAINT_PLAYER = 0x200,               // "player one"
        PAINT_LIVES = 0x400,
        PAINT_GAME_OVER = 0x800,
        PAINT_POWER_PELLETS = 0x80000,
        PAINT_BLINK_MAZE = 0x100000,        // in its other colours, without the nest's door
        PAINT_MAZE_AFTER_BLINK = 0x200000,  // in its own ones, without the door
        PAINT_PUCKMAN = 0x800000,
        PAINT_GHOSTS = 0x1000000
    };

    CGameSettings *m_pSettings;     // 0x38: CBridge's
    CGameLayoutCommon m_Layout;     // 0x40
    CMaze m_Maze;                   // 0x48
    CGhostAI m_Ghosts[CGhostAI::COUNT];     // CGameSettings' 0x8b8
    CFruitAI m_Fruit;                       // CGameSettings' 0x1c58

    enum { DIGITS_WHITE, DIGITS_BLUE, DIGITS_PINK };

    explicit CGameLoop(CGameSettings *settings);
    void Init();
    void FrameProc(int ticks);
    void Paint(NamcoWorks::System::Rendering::Renderer *renderer);
    void AddScheduledTask(int task, int time);
    void DrawScore(int x, int y, int score, int digits);
    void InitFruitDataForTheCurrentStage();
    void ClearFruitTask();
    void PostEyesSound();
    void PauseGame();
    void DrawFruitsList();
    static int GetDigitWidth(int frame);

private:
    void ExecuteTask(int task);
    void InitPlayerLevelData();
    void InitLevelAndDifficulty();
    void CleanupDeadPac();
    void ChangeCRAM();
    void RestoreCRAM();
    void PrepareNextLevelData();
    bool IsLastStage();
    void DrawLives();
    void DrawHighScore();
    void DrawCurrentScore();
    void DrawText(const char *frame, int place);
};
