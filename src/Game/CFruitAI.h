// CFruitAI (libfmk.so, arm64): the fruit: it bounces in by a tunnel, once around the nest and out by a tunnel again. It
// finds its way as the monsters do.
// New, for stages with m_bFruitFromNest: it appears above the nest, walks about, and then goes to a power pellet, and both are gone.
// The pellets that it comes across become fat ones.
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
    int m_nBurstTime;               // new: how long its end is still seen

    CFruitAI();
    void Init(CMaze *maze);
    void InitState();
    bool CanGetUpdate() override;
    void RunSingleFrame(int ticks);
    void RunSingleMove();
    void CheckDisplayFruit();
    bool Appear();
    void Remove();
    void GoTo(CMaze::Point tile);
    void Draw();
    void DrawBurst(NamcoWorks::System::Rendering::Renderer *renderer);
    void DrawFruitScore();
    void SuspendGameFruitAI(FruitAISuspendGameData *data);
    bool ResumeGameFruitAI(const FruitAISuspendGameData *data);

private:
    void GhostMoveInNormalState() override;
    bool IsFromNest();
    void AppearAboveNest();
    void RunFromNest();
    void Burst();
    int GetIndex(CMaze::Point tile);
    CMaze::Point FindPlace(CMaze::Point from);
    CMaze::Point FindPowerPellet();
    int FindWay(CMaze::Point to);
};
