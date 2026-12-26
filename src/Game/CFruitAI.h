// CFruitAI (libfmk.so, arm64): the fruit: it bounces in by a tunnel, once around the nest and out by a tunnel again. It
// finds its way as the monsters do.
#pragma once
#include "Game/CGhostAI.h"

struct FruitAISuspendGameData;

class CFruitAI : public CGhostAI
{
public:
    int m_nBounce;                  // 0x03c: 0 or 1: up or down
    int m_nWaypoint;                // 0x4e8: the one in m_Waypoints it is on its way to
    int m_nBounceTime;              // 0x4ec
    CMaze::Point m_Waypoints[4];    // 0x4f0

    CFruitAI();
    void Init(CMaze *maze);
    void InitState();
    bool CanGetUpdate() override;
    void RunSingleFrame(int ticks);
    void RunSingleMove();
    void CheckDisplayFruit();
    bool Appear();
    void Remove();
    void Draw();
    void DrawFruitScore();
    void SuspendGameFruitAI(FruitAISuspendGameData *data);
    bool ResumeGameFruitAI(const FruitAISuspendGameData *data);

private:
    void GhostMoveInNormalState() override;
};
