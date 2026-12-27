// CGhostAI (libfmk.so, arm64): a monster: where it is, how it finds its way, and the nest. The four are 0 Blinky, 1 Pinky,
// 2 Inky and 3 Clyde, as the pictures' names have it. A place is as CPuckmanAI's.
#pragma once
#include "Game/CMaze.h"

struct GhostAISuspendGameData;

class CGhostAI
{
public:
    enum { BLINKY, PINKY, INKY, CLYDE, COUNT };
    enum { SPEED_NORMAL, SPEED_SLOW, SPEED_FAST, SPEED_PANIC, SPEED_ANGRY, SPEED_ANGRIER, SPEEDS };     // m_uSpeeds'

    // m_eDead: caught, its eyes go back into the nest
    enum { DEAD_NOT, DEAD_TO_DOOR, DEAD_INTO_NEST, DEAD_TO_LEFT, DEAD_TO_RIGHT };

    // m_eHome
    enum { HOME_WAITS, HOME_LEFT, HOME_THROUGH_DOOR, HOME_TO_MIDDLE };

    int m_nGhost;                       // 0x008
    int m_nX;                           // 0x00c
    int m_nY;                           // 0x010
    CMaze::Point m_Next;                // 0x01c: the cell it comes to next
    CMaze::Point m_Step;                // 0x024: one step
    CMaze::Point m_NextStep;            // 0x02c: from the middle of that cell on
    CMaze::Point m_Tile;                // 0x034: the cell it is in
    int m_nDirection;                   // 0x048: CStageData's DIRECTION_
    int m_nNextDirection;               // 0x049
    unsigned int m_uSpeeds[SPEEDS];     // 0x04c: as CPuckmanAI's
    int m_eDead;                        // 0x068
    int m_eHome;                        // 0x06c
    bool m_bPanic;                      // 0x070: blue; stays set while only its eyes are left
    bool m_bTurnRound;                  // 0x071: at the next cell
    unsigned char m_WaysTaken[CGameSettings::MOST_MAP_SIZE];     // 0x072: a bit for each direction the eyes took from a cell
    CMaze::Point m_Rest;                // 0x4d4: a power pellet's cell, where it goes when it does not chase
    CMaze *m_pMaze;                     // 0x4e0
    static bool m_bReturnToView;        // new: in a maze that scrolls, those outside of the view come back into it

    CGhostAI();
    virtual ~CGhostAI() {}
    void Init(int ghost, CMaze *maze);
    void ResetState();
    void InitState();
    virtual bool CanGetUpdate();
    void RunSingleMove();
    void MoveWhenKilled();
    void MoveAtHome();
    void Draw();
    bool PlaceAt(CMaze::Point tile);
    void SuspendGameGhostAI(GhostAISuspendGameData *data);
    bool ResumeGameGhostAI(const GhostAISuspendGameData *data);

protected:
    void SetNextDirection(int direction);
    void Move();
    virtual void GhostMoveInNormalState();

private:
    void WrapNextTile(int &tile, int count, int directionAtFirst, int directionAtLast);
    void MoveMiddle();
    void GhostExitHomeAction();
    void BackHome();
};
