// CFruitAI, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CFruitAI.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/SoundLoader.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorksApi/Math/Utils.h"

enum { BOUNCE_TIME = 150 };

// 0x2c6e8c
CFruitAI::CFruitAI() : m_nBounce(0), m_nWaypoint(0), m_nBounceTime(0), m_Waypoints()
{
}

// 0x2b412c
void CFruitAI::Init(CMaze *maze)
{
    m_pMaze = maze;
    InitState();
    m_nBounce = 0;
    m_bPanic = false;
    m_bTurnRound = false;
}

// 0x2b4168: nowhere in the maze
void CFruitAI::InitState()
{
    m_Tile = m_Next = { -240, -256 };
    m_eDead = DEAD_NOT;
    m_nX = m_nY = 0;
    m_nBounceTime = 0;
    SetNextDirection(CStageData::DIRECTION_LEFT);
    m_nDirection = m_nNextDirection;
    m_Step = m_NextStep;
}

// 0x2b41c4
bool CFruitAI::CanGetUpdate()
{
    return true;
}

// 0x2c3174
void CFruitAI::RunSingleFrame(int ticks)
{
    m_nBounceTime = m_nBounceTime - ticks;
    if (0 < m_nBounceTime)
        return;
    m_nBounceTime = BOUNCE_TIME;
    m_nBounce = m_nBounce ^ 1;
}

// 0x2cb2e0: a step further, in every fourth. It is gone after the last of its places.
void CFruitAI::RunSingleMove()
{
    if (!m_pMaze->m_pSettings->m_Puckman.m_bDead && m_nBounce == 0)
        SoundLoader::GetInstance()->PlayIfSilent(SoundLoader::SOUND_FRUIT_BOUNCE);
    const CMaze::Point &waypoint = m_Waypoints[m_nWaypoint];
    if (m_Next.x == waypoint.x && m_Next.y == waypoint.y) {
        if (m_nWaypoint < 3) {
            m_nWaypoint = m_nWaypoint + 1;
        } else {
            m_pMaze->m_pSettings->m_bFruitEaten = false;     // it got away
            Remove();
        }
    }
    if ((m_pMaze->m_pSettings->m_uStepBit & 0x22222222) != 0)
        Move();
}

// 0x2cae38
void CFruitAI::Remove()
{
    m_nWaypoint = 0;
    m_pMaze->m_pSettings->m_bFruitShown = false;
    SoundLoader::GetInstance()->StopSound(SoundLoader::SOUND_FRUIT_BOUNCE);
}

// 0x2c5c20
void CFruitAI::GhostMoveInNormalState()
{
    SetNextDirection(m_pMaze->CalcPath(m_Next, m_nNextDirection, m_Waypoints[m_nWaypoint], true, nullptr));
}

// 0x2fd670, with Appear: once for each of the stage's numbers of pellets, when so many are eaten
void CFruitAI::CheckDisplayFruit()
{
    CGameSettings *settings = m_pMaze->m_pSettings;
    const std::vector<int> &shownAfter = CProgressData::GetInstance()->GetStage(settings->m_nLevel).m_FruitShownAfter;
    size_t i = 0;
    while (i < shownAfter.size() && (shownAfter[i] != settings->m_nPelletsEaten || (settings->m_uFruitsShown >> i & 1) != 0))
        i++;
    if (i < shownAfter.size() && Appear())
        settings->m_uFruitsShown |= 1u << i;
}

// part of 0x2fd670: It comes in at one end of a tunnel, and leaves at one, any of them: below the nest at its right, above it at
// its left, below it again, and out. False when it cannot come now.
bool CFruitAI::Appear()
{
    // by the direction it comes in
    static const CMaze::Point tiles[4] = {{2, 0}, {0, 0}, {0, 0}, {0, 2}};      // 0x4afd20, 0x4afd40
    static const CMaze::Point places[4] = {{4, 4}, {4, 0}, {0, 4}, {4, 4}};     // 0x4afd10, 0x4afd30
    static const CMaze::Point exits[4] = {{3, 0}, {0, -2}, {-2, 0}, {0, 3}};    // 0x4afd50, 0x4afd60
    CGameSettings *settings = m_pMaze->m_pSettings;
    const std::vector<CMaze::Tunnel> &tunnels = m_pMaze->m_Tunnels;
    if (settings->m_Puckman.m_bDead || settings->m_bFruitShown || tunnels.empty())
        return false;
    m_nWaypoint = 0;
    const CMaze::Tunnel &in = tunnels[(size_t)NamcoWorksApi::Math::Rand::GenInt((int)tunnels.size())];
    const CMaze::Tunnel &out = tunnels[(size_t)NamcoWorksApi::Math::Rand::GenInt((int)tunnels.size())];
    m_Next = { in.m_Tile.x + tiles[in.m_nDirection].x, in.m_Tile.y + tiles[in.m_nDirection].y };
    m_nX = m_Next.x * 8 + places[in.m_nDirection].x;
    m_nY = m_Next.y * 8 + places[in.m_nDirection].y;
    SetNextDirection(in.m_nDirection);
    m_nDirection = m_nNextDirection;
    m_Step = m_NextStep;
    const CStageData::Place &nestDoor = CStageData::GetInstance()->m_NestDoor;
    CMaze::Point door = CMaze::EditorTile2GameTile(nestDoor.x, nestDoor.y);
    m_Waypoints[0] = m_Waypoints[2] = { door.x - 5, door.y + 5 };
    m_Waypoints[1] = { door.x + 4, door.y - 1 };
    m_Waypoints[3] = { out.m_Tile.x + exits[out.m_nDirection].x, out.m_Tile.y + exits[out.m_nDirection].y };
    CBridge::GetInstance()->m_pGameLoop->InitFruitDataForTheCurrentStage();
    settings->m_bFruitShown = true;
    return true;
}

// 0x40a1e4
void CFruitAI::Draw()
{
    CBridge *bridge = CBridge::GetInstance();
    CMaze::Point place = CMaze::WorldToScreenCoordinates(m_nX, m_nY);
    int frame = m_pMaze->m_pSettings->m_nFruitFrame;
    int room = bridge->m_nTileSize / 2 * 2 + bridge->m_nTileSize - bridge->m_pFruits->GetFrameHeight(frame);
    bridge->m_pFruits->PaintFrame(frame, place.x, place.y - (room >> 1) + room * m_nBounce, 0);
}

// 0x40ac2c: where it was eaten
void CFruitAI::DrawFruitScore()
{
    if (m_pMaze->m_pSettings->m_bFruitShown)
        return;
    CMaze::Point place = CMaze::WorldToScreenCoordinates(m_nX, m_nY);
    CBridge::GetInstance()->m_pGameLoop->DrawScore(place.x, place.y, m_pMaze->m_pSettings->m_nFruitScore, CGameLoop::DIGITS_PINK);
}
