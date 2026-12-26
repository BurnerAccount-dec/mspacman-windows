// The game left unfinished as the saved state has it (libfmk.so, arm64): a structure for each part of the game, laid out as in
// the game's file, each with the sum of its bytes at its end. What a member is, is told where the part itself has it.
// Members named after their offset are not used by this build; their values are the ones the game has in them.
#pragma once
#include "Game/CGameSettings.h"
#include <cstddef>

// parts of each function that fills one in the game
template <class T> int GetSuspendDataSum(const T &data)
{
    const unsigned char *bytes = (const unsigned char *)&data;
    int sum = 0;
    for (size_t i = 0; i < offsetof(T, m_nSum); i++)
        sum = sum + bytes[i];
    return sum;
}

struct PuckmanAISuspendGameData
{
    signed char m_nDirection;       // 0x00
    int m_nX;                       // 0x04
    int m_nY;                       // 0x08
    int m_n0c;
    int m_n10;
    int m_nTileX;                   // 0x14
    int m_nTileY;                   // 0x18
    int m_nStepX;                   // 0x1c
    int m_nStepY;                   // 0x20
    int m_nDemoTileX;               // 0x24: the demo's; else where she started
    int m_nDemoTileY;               // 0x28
    int m_nNextStepX;               // 0x2c: the one the keys ask for
    int m_nNextStepY;               // 0x30
    int m_n34;
    int m_n38;
    signed char m_nNextDirection;   // 0x3c
    bool m_bPower;                  // 0x3d
    signed char m_nTunnel;          // 0x3e: only set during a step
    bool m_b3f;
    bool m_bStopped;                // 0x40
    unsigned int m_uSpeeds[3];      // 0x44
    int m_nDelay;                   // 0x50
    int m_nEatenBefore;             // 0x54
    int m_eDeath;                   // 0x58
    int m_nDeathTime;               // 0x5c
    int m_n60;
    int m_n64;
    unsigned int m_uKeys;           // 0x68
    bool m_bDead;                   // 0x6c
    signed char m_nFrame;           // 0x6d
    int m_n70;
    short m_nIndex;                 // 0x74
    short m_nNeighbors[4];          // 0x76: the cells around it, by direction
    int m_nSum;                     // 0x80
};

struct FruitAISuspendGameData
{
    int m_nGhost;                   // 0x00: 2
    int m_nX;                       // 0x04
    int m_nY;                       // 0x08
    int m_nNext[2];                 // 0x0c
    int m_nStep[2];                 // 0x14
    int m_nNextStep[2];             // 0x1c
    int m_nTile[2];                 // 0x24
    int m_nBounce;                  // 0x2c
    signed char m_nDirection;       // 0x30
    signed char m_nNextDirection;   // 0x31
    int m_eDead;                    // 0x34
    bool m_bPanic;                  // 0x38
    bool m_bTurnRound;              // 0x39
    signed char m_nWaypoint;        // 0x3a
    int m_nBounceTime;              // 0x3c
    signed char m_Waypoints[4][2];  // 0x40
    int m_nSum;                     // 0x48
};

struct GhostAISuspendGameData
{
    int m_nGhost;                   // 0x00
    int m_nX;                       // 0x04
    int m_nY;                       // 0x08
    int m_n0c;
    int m_n10;
    int m_nNext[2];                 // 0x14
    int m_nStep[2];                 // 0x1c
    int m_nNextStep[2];             // 0x24
    int m_nTile[2];                 // 0x2c
    int m_n34;                      // 4
    int m_n38;
    int m_n3c;
    signed char m_nDirection;       // 0x40
    signed char m_nNextDirection;   // 0x41
    unsigned int m_uSpeeds[6];      // 0x44
    int m_nColors;                  // 0x5c: blue or white, which this build tells from the time left
    int m_eDead;                    // 0x60
    int m_eHome;                    // 0x64
    bool m_bPanic;                  // 0x68
    bool m_bTurnRound;              // 0x69
    unsigned char m_WaysTaken[CGameSettings::MAP_SIZE];     // 0x6a
    int m_nRest[2];                 // 0x4cc
    int m_nSum;                     // 0x4d4
};

struct MazeSuspendGameData
{
    int m_n00;                      // 750
    signed char m_n04;
    signed char m_n05;
    bool m_bPowerPelletsShown;      // 0x06
    int m_nSiren;                   // 0x08
    int m_nSirenStep;               // 0x0c
    int m_nNextSiren;               // 0x10
    int m_nSum;                     // 0x14
};

struct GameSettingsSuspendGameData
{
    struct Task
    {
        unsigned char m_nTask;
        int m_nTime;
    };

    enum { MOST_TASKS = 10 };

    // these are encoded: PacManTEWindow::EncodeValue
    unsigned int m_uFactoredScore;  // 0x00: for tournaments; else the score
    unsigned int m_uScore;          // 0x04
    unsigned int m_uGhostRun;       // 0x08
    unsigned int m_uFruitRun;       // 0x0c
    bool m_bFruitEaten;             // 0x10
    unsigned int m_uStageRun;       // 0x14
    bool m_bStageWithoutDeath;      // 0x18
    unsigned int m_uLivesLeft;      // 0x1c
    unsigned short m_uLevel;        // 0x20
    bool m_bDemo;                   // 0x22
    unsigned char m_uLives;         // 0x23

    unsigned char m_nState;         // 0x24
    unsigned char m_nTasks;         // 0x25
    Task m_Tasks[MOST_TASKS];       // 0x28
    unsigned char m_u78[20];
    unsigned int m_uPaint;          // 0x8c
    bool m_b90;
    unsigned char m_PlayerPellets[CGameSettings::MAP_SIZE];     // 0x91
    int m_nChanges[7];              // 0x4f4
    unsigned char m_Vram[CGameSettings::MAP_SIZE];              // 0x510
    int m_nChange;                  // 0x970
    int m_nChangeTime;              // 0x974
    int m_nGhostTime;               // 0x978
    int m_nGhostFrame;              // 0x97c
    int m_nBlinkTime;               // 0x980
    unsigned int m_uStepBit;        // 0x984
    int m_nStepTime;                // 0x988
    bool m_bFewPellets;             // 0x98c
    bool m_bFewestPellets;          // 0x98d
    int m_nFewPellets;              // 0x990: the stage's
    int m_nFewestPellets;           // 0x994
    int m_nLeaveAt[3];              // 0x998: Inky's, Pinky's and Clyde's
    int m_nWaitTime;                // 0x9a4
    int m_nWaited;                  // 0x9a8
    int m_nEatenAfterDeath;         // 0x9ac
    int m_nPowerSteps;              // 0x9b0
    int m_nPowerLeft;               // 0x9b4
    int m_nFruitPlace[2];           // 0x9b8: on the screen; worked out again
    bool m_bFruitShown;             // 0x9c0
    unsigned char m_nFruit;         // 0x9c1: its number in the list of fruits
    int m_nFruitFrame;              // 0x9c4
    int m_nFruitScore;              // 0x9c8
    unsigned int m_uFruitsShown;    // 0x9cc
    int m_nKiller;                  // 0x9d0
    int m_nGhostsEaten;             // 0x9d4
    int m_nCaught;                  // 0x9d8
    int m_nKillPhase;               // 0x9dc
    short m_nExtraLives;            // 0x9e0
    int m_nPelletsEaten;            // 0x9e4
    int m_nEatenFor[3];             // 0x9e8: Pinky's, Inky's and Clyde's
    bool m_bAfterDeath;             // 0x9f4
    int m_n9f8;                     // 750
    bool m_b9fc;
    bool m_bShowAllLives;           // 0x9fd
    int m_nPellets;                 // 0xa00
    int m_na04;
    int m_na08;
    bool m_ba0c;                    // the walls are there
    int m_nSum;                     // 0xa10
};

struct SuspendedGame
{
    unsigned char m_nContinues;             // 0x0000
    bool m_bStarted;                        // 0x0001
    PuckmanAISuspendGameData m_Puckman;     // 0x0004
    FruitAISuspendGameData m_Fruit;         // 0x0088
    GhostAISuspendGameData m_Ghosts[4];     // 0x00d4
    MazeSuspendGameData m_Maze;             // 0x1434
    GameSettingsSuspendGameData m_Settings; // 0x144c
    int m_nSum;                             // 0x1e60
};

static_assert(sizeof(PuckmanAISuspendGameData) == 0x84 && offsetof(PuckmanAISuspendGameData, m_uKeys) == 0x68 &&
              offsetof(PuckmanAISuspendGameData, m_nNeighbors) == 0x76, "PuckmanAISuspendGameData is not laid out as the game's");
static_assert(sizeof(FruitAISuspendGameData) == 0x4c && offsetof(FruitAISuspendGameData, m_Waypoints) == 0x40,
              "FruitAISuspendGameData is not laid out as the game's");
static_assert(sizeof(GhostAISuspendGameData) == 0x4d8 && offsetof(GhostAISuspendGameData, m_eDead) == 0x60 &&
              offsetof(GhostAISuspendGameData, m_nRest) == 0x4cc, "GhostAISuspendGameData is not laid out as the game's");
static_assert(sizeof(MazeSuspendGameData) == 0x18, "MazeSuspendGameData is not laid out as the game's");
static_assert(sizeof(GameSettingsSuspendGameData) == 0xa14 && offsetof(GameSettingsSuspendGameData, m_Vram) == 0x510 &&
              offsetof(GameSettingsSuspendGameData, m_nFruitPlace) == 0x9b8 && offsetof(GameSettingsSuspendGameData, m_nPellets) == 0xa00,
              "GameSettingsSuspendGameData is not laid out as the game's");
static_assert(sizeof(SuspendedGame) == 0x1e64 && offsetof(SuspendedGame, m_Settings) == 0x144c, "SuspendedGame is not laid out as the game's");
