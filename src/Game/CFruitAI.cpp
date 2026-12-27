// CFruitAI, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CFruitAI.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/SoundLoader.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorksApi/Math/Utils.h"

using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Color;

enum { BOUNCE_TIME = 150, BURST_TIME = 500 };

// 0x2c6e8c
CFruitAI::CFruitAI() : m_nBounce(0), m_nWaypoint(0), m_nBounceTime(0), m_Waypoints(), m_nBurstTime(0)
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
    m_nBurstTime = 0;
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
    m_nBurstTime = m_nBurstTime - ticks < 0 ? 0 : m_nBurstTime - ticks;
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
    if (IsFromNest()) {
        RunFromNest();
        return;
    }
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
    if (IsFromNest()) {
        if (m_pMaze->m_pSettings->m_Vram[GetIndex(m_Waypoints[3])] != CProgressData::TILE_POWER_PELLET)
            m_Waypoints[3] = FindPowerPellet();         // she ate it
        bool there = m_Next.x == m_Waypoints[m_nWaypoint].x && m_Next.y == m_Waypoints[m_nWaypoint].y;
        SetNextDirection(FindWay(m_Waypoints[there && m_nWaypoint < 3 ? m_nWaypoint + 1 : m_nWaypoint]));
        return;
    }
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
    if (settings->m_Puckman.m_bDead || settings->m_bFruitShown)
        return false;
    if (IsFromNest()) {
        AppearAboveNest();
        return true;
    }
    if (tunnels.empty())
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

// ---------------------------------------------------------------- new: from the nest to a power pellet

bool CFruitAI::IsFromNest()
{
    return CProgressData::GetInstance()->GetStage(m_pMaze->m_pSettings->m_nLevel).m_bFruitFromNest;
}

int CFruitAI::GetIndex(CMaze::Point tile)
{
    return CMaze::TilePos2VRAM(tile.x, tile.y);
}

// above the nest's door, where Blinky is at first, with three places to go to before the power pellet
void CFruitAI::AppearAboveNest()
{
    const CMaze::GhostStart &door = m_pMaze->m_GhostStarts[BLINKY];
    m_nWaypoint = 0;
    m_Tile = m_Next = door.m_Tile;
    m_nX = door.m_Place.x;
    m_nY = door.m_Place.y;
    SetNextDirection(NamcoWorksApi::Math::Rand::GenInt(2) == 0 ? CStageData::DIRECTION_LEFT : CStageData::DIRECTION_RIGHT);
    m_nDirection = m_nNextDirection;
    m_Step = m_NextStep;
    if (m_nDirection == CStageData::DIRECTION_RIGHT)
        m_Next.x = m_Next.x + m_Step.x;     // it is between two cells
    CMaze::Point from = door.m_Tile;
    for (int i = 0; i < 3; i++)
        from = m_Waypoints[i] = FindPlace(from);
    m_Waypoints[3] = FindPowerPellet();
    CBridge::GetInstance()->m_pGameLoop->InitFruitDataForTheCurrentStage();
    m_pMaze->m_pSettings->m_bFruitShown = true;
}

// any road that is not near
CMaze::Point CFruitAI::FindPlace(CMaze::Point from)
{
    enum { TRIES = 50, FAR_AWAY = 15 };
    const CStageData *stage = CStageData::GetInstance();
    for (int i = 0; i < TRIES; i++) {
        CMaze::Point tile = CMaze::EditorTile2GameTile(NamcoWorksApi::Math::Rand::GenInt(stage->m_nColumns), NamcoWorksApi::Math::Rand::GenInt(stage->m_nRows));
        unsigned char cell = m_pMaze->m_pSettings->m_Vram[GetIndex(tile)];
        if (cell == CProgressData::TILE_WALL || cell == CProgressData::TILE_POWER_PELLET)
            continue;
        int length;
        m_pMaze->FindWay(GetIndex(from), GetIndex(tile), length);
        if (FAR_AWAY <= length)
            return tile;
    }
    return from;
}

// any that is left; else the nest's door, where it gets away
CMaze::Point CFruitAI::FindPowerPellet()
{
    std::vector<CMaze::Point> pellets;
    for (int i = 0; i < CMaze::GetMapSize(); i++) {
        if (m_pMaze->m_pSettings->m_Vram[i] == CProgressData::TILE_POWER_PELLET)
            pellets.push_back(CMaze::VRAM2TilePos(i));
    }
    if (pellets.empty())
        return m_pMaze->m_GhostStarts[BLINKY].m_Tile;
    return pellets[(size_t)NamcoWorksApi::Math::Rand::GenInt((int)pellets.size())];
}

// from the next cell on, not back, and around the other power pellets when it can
int CFruitAI::FindWay(CMaze::Point to)
{
    int length;
    int way = m_pMaze->FindWay(GetIndex(m_Next), GetIndex(to), length, m_nNextDirection ^ 2, false);
    if (way == -1)
        way = m_pMaze->FindWay(GetIndex(m_Next), GetIndex(to), length, m_nNextDirection ^ 2);
    return way != -1 ? way : m_pMaze->CalcRandomPath(m_Next, m_nNextDirection);
}

void CFruitAI::RunFromNest()
{
    CGameSettings *settings = m_pMaze->m_pSettings;
    if ((settings->m_uStepBit & 0x22222222) == 0)
        return;
    Move();
    unsigned char &cell = settings->m_Vram[GetIndex(m_Tile)];
    if (cell == CProgressData::TILE_POWER_PELLET) {
        Burst();
        return;
    }
    if (cell == CProgressData::TILE_PELLET)
        cell = CProgressData::TILE_FAT_PELLET;
    if (m_Tile.x != m_Waypoints[m_nWaypoint].x || m_Tile.y != m_Waypoints[m_nWaypoint].y)
        return;
    if (m_nWaypoint < 3) {
        m_nWaypoint = m_nWaypoint + 1;
    } else {
        settings->m_bFruitEaten = false;    // there was no power pellet left
        Remove();
    }
}

// With the power pellet. That one does not have to be eaten any more.
void CFruitAI::Burst()
{
    CGameSettings *settings = m_pMaze->m_pSettings;
    int index = GetIndex(m_Tile);
    settings->m_Vram[index] = settings->m_PlayerPellets[index] = CProgressData::TILE_ROAD;
    settings->m_nPellets = settings->m_nPellets - 1;
    settings->m_bFruitEaten = false;
    m_nBurstTime = BURST_TIME;
    Remove();
    SoundLoader::GetInstance()->PlaySound(SoundLoader::SOUND_PELLET_FRUIT);
    Scripts::OnFruitBurst(m_Tile);
}

// before the places it still has to go to
void CFruitAI::GoTo(CMaze::Point tile)
{
    if (m_nWaypoint == 3)
        m_nWaypoint = 2;
    m_Waypoints[m_nWaypoint] = tile;
}

// eight sparks in the power pellets' colour
void CFruitAI::DrawBurst(Renderer *renderer)
{
    static const int sides[8][2] = { { 10, 0 }, { 7, 7 }, { 0, 10 }, { -7, 7 }, { -10, 0 }, { -7, -7 }, { 0, -10 }, { 7, -7 } };
    if (m_nBurstTime == 0)
        return;
    int cell = CBridge::GetInstance()->m_nTileSize;
    int size = cell * m_nBurstTime / BURST_TIME / 2 + 1;
    int distance = cell * 2 * (BURST_TIME - m_nBurstTime) / BURST_TIME;
    CMaze::Point place = CMaze::WorldToScreenCoordinates(m_nX, m_nY);
    renderer->PushColor();
    renderer->SetColor(Color(CStageData::GetInstance()->m_PelletColors[1]));
    for (const int *side : sides)
        renderer->FillRect(place.x + distance * side[0] / 10 - size / 2, place.y + distance * side[1] / 10 - size / 2, size, size);
    renderer->PopColor();
}

// ---------------------------------------------------------------- drawing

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
