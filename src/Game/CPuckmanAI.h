// CPuckmanAI (libfmk.so, arm64): Ms. Pac-Man: where she is in the maze, how she moves, and what she eats. A place is in
// eighths of a cell of the map, which is turned: x grows to the left. In
// the demo she plays by herself.
#pragma once

class CMaze;
struct PuckmanAISuspendGameData;
namespace NamcoWorks { namespace System { namespace Rendering { class Renderer; } } }

class CPuckmanAI
{
public:
    enum { DEATH_WAITS, DEATH_TURNS, DEATH_OVER };      // m_eDeath: nothing moves, she turns round, she is gone
    enum { SPEED_NORMAL, SPEED_POWER, SPEED_FAST };     // m_uSpeeds'

    int m_nDirection;           // 0x00: CStageData's DIRECTION_
    int m_nX;                   // 0x04
    int m_nY;                   // 0x08
    int m_nTileX;               // 0x14: the cell of the map she is in
    int m_nTileY;               // 0x18
    int m_nIndex;               // 0x80: the same, as an index
    int m_nStepX;               // 0x1c: one step
    int m_nStepY;               // 0x20
    bool m_bPower;              // 0x3d: a power pellet works
    bool m_bStopped;            // 0x40: by a wall
    unsigned int m_uSpeeds[3];  // 0x44: a bit for each of 32 steps, set when she moves in it
    int m_nEatenBefore;         // 0x54: how many pellets she had eaten at her last step
    int m_eDeath;               // 0x58: DEATH_
    int m_nDeathTime;           // 0x5c
    bool m_bDead;               // 0x78
    int m_nDeathFrame;          // 0x7a: how many of her pictures are over
    int m_nDelay;               // 0x50: steps to wait after a pellet; below -1, steps to be fast for; else -1
    int m_nFrameTime;           // 0x64
    unsigned int m_uKeys;       // 0x68: CBridge's
    CMaze *m_pMaze;             // 0x70
    int m_nFrame;               // 0x79: 0 to 3
    int m_nEatTime;             // 0x8c: how long she sounds as if she ate
    int m_nEatDistance;         // 0x90: since the last pellet

    CPuckmanAI();
    void ResetState();
    void InitState();
    void RunSingleFrame(int ticks);
    void RunSingleMove();
    void UpdateEatCycle();
    void Draw();
    bool PlaceAt(int tileX, int tileY);
    void SuspendGamePuckmanAI(PuckmanAISuspendGameData *data);
    bool ResumeGamePuckmanAI(const PuckmanAISuspendGameData *data);

private:
    void RunDeadStates(int ticks);
    void SetDirection(int direction);
    void MoveInDemoState();
    void UpdateTile();
    void CheckForEatedItems();
};
