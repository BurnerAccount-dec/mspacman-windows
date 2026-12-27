// CGameSettings (libfmk.so, arm64): the state of a game that is going on, which can be saved and gone on with. (The game keeps the score and the stage encoded.)
#pragma once
#include "Game/CPuckmanAI.h"
#include <vector>

class CFruitAI;
class CGhostAI;
struct GameSettingsSuspendGameData;

// something to do in a while: CGameLoop's TASK_
struct TTask
{
    int m_nTask;    // 0x0
    int m_nTime;    // 0x4: milliseconds left
};

struct CGameSettings
{
    enum {
        MAP_COLUMNS = 32,   // of the game's own mazes, in a saved game
        MAP_ROWS = 35,      // the map goes down a column first
        MAP_SIZE = MAP_COLUMNS * MAP_ROWS,
        MOST_COLUMNS = 84,  // of a player's own maze: three times as many
        MOST_ROWS = 93,
        MOST_MAP_SIZE = (MOST_COLUMNS + 4) * (MOST_ROWS + 4)
    };

    int m_nScore;                               // 0x0004
    int m_nLives;                               // 0x001a: with the one that is played
    int m_nGhostRun;                            // 0x0008: monsters caught after another with the same power pellet
    int m_nFruitRun;                            // 0x000c: fruits eaten without missing one between them
    int m_nStageRun;                            // 0x0010: stages without a life lost
    int m_nLivesLeft;                           // 0x0014: when the game is won
    int m_nLevel;                               // 0x00d0: the stage, from 0
    bool m_bFruitEaten;                         // 0x00d4: the last one was
    bool m_bStageWithoutDeath;                  // 0x00d5
    int m_nState;                               // 0x07b0: CGameLoop's STATE_
    std::vector<TTask> m_Tasks;                 // 0x07b4
    unsigned int m_uPaint;                      // 0x0818: CGameLoop's PAINT_
    CPuckmanAI m_Puckman;                       // 0x0820
    CGhostAI *m_pGhosts;                        // 0x08b8: four, CGameLoop's
    CFruitAI *m_pFruit;                         // 0x1c58: CGameLoop's
    unsigned char m_PlayerPellets[MOST_MAP_SIZE];   // 0x2150: the pellets that are left, and roads
    unsigned char m_Vram[MOST_MAP_SIZE];            // 0x25cc: what is shown: walls, roads and pellets
    int m_nChanges[7];                          // 0x25b0: when the monsters turn to rest or chase
    int m_nChange;                              // 0x2a2c: how many of them are over; they rest before an odd one
    int m_nChangeTime;                          // 0x2a30
    int m_nGhostTime;                           // 0x2a34
    int m_nGhostFrame;                          // 0x2a38: 0 or 1
    int m_nBlinkTime;                           // 0x2a3c: the power pellets'
    unsigned int m_uStepBit;                    // 0x2a40: goes round all 32 bits, one each step
    int m_nStepTime;                            // 0x2a44: not used up by steps yet, in sixteenths of a millisecond
    bool m_bFewPellets;                         // 0x2a48: so few are left that Blinky is faster
    bool m_bFewestPellets;                      // 0x2a49: and faster still
    int m_nLeaveAt[4];                          // 0x2a54: how many pellets she eats before each monster leaves the nest
    int m_nWaitTime;                            // 0x2a60: without eating for so long, one leaves anyway
    int m_nWaited;                              // 0x2a64
    int m_nEatenAfterDeath;                     // 0x2a68
    int m_nPowerSteps;                          // 0x2a6c: how long a power pellet works in this stage
    int m_nPowerLeft;                           // 0x2a70
    bool m_bFruitShown;                         // 0x2a7c
    int m_nFruit;                               // 0x2a7d: its number in the list of fruits, from 0
    int m_nFruitFrame;                          // 0x2a80
    int m_nFruitScore;                          // 0x2a84
    unsigned int m_uFruitsShown;                // 0x2a88: a bit for each time it comes in a stage
    int m_nKiller;                              // 0x2a8c: from 1, the monster that caught her or was caught; 0 for none
    int m_nGhostsEaten;                         // 0x2a90: with the last power pellet
    int m_nCaught;                              // 0x2a94: from 1, the one that is only eyes from the next step on
    int m_nKillPhase;                           // 0x2a98: the game stands still while one is caught: 1, then 2 at its end
    int m_nExtraLives;                          // 0x2a9c: given for points
    int m_nPelletsEaten;                        // 0x2aa0
    int m_nEatenFor[4];                         // 0x2aa4: while each monster was the next to leave
    bool m_bAfterDeath;                         // 0x2ab0: they leave by m_nEatenAfterDeath
    bool m_bShowAllLives;                       // 0x2ab9: with the one that is about to be played
    int m_nPellets;                             // 0x2abc: all of the stage's

    void SuspendGameGameSettings(GameSettingsSuspendGameData *data);
    bool ResumeGameGameSettings(const GameSettingsSuspendGameData *data);
};
