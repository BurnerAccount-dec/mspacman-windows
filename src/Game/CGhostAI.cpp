// CGhostAI, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CGhostAI.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Mods/Effects.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorksApi/Math/Utils.h"
#include <cstring>

enum { NO_REST = -666 };        // m_Rest's, in a maze without power pellets

bool CGhostAI::m_bReturnToView = true;

// 0x2c6e60
CGhostAI::CGhostAI() : m_nGhost(0), m_nX(0), m_nY(0), m_Next(), m_Step(), m_NextStep(), m_Tile(), m_nDirection(0),
      m_nNextDirection(0), m_WaysTaken(), m_Rest{NO_REST, NO_REST}, m_pMaze(nullptr)
{
    ResetState();
}

// 0x2b41f4
void CGhostAI::Init(int ghost, CMaze *maze)
{
    m_nGhost = ghost;
    m_pMaze = maze;
    InitState();
    m_bPanic = false;
    m_bTurnRound = false;
}

// 0x2b423c
void CGhostAI::ResetState()
{
    for (unsigned int &speed : m_uSpeeds)
        speed = 0;
    m_eDead = DEAD_NOT;
    m_eHome = HOME_WAITS;
    m_bPanic = false;
    m_bTurnRound = false;
}

// 0x2d0afc: at its first place, with one of the power pellets to rest at
void CGhostAI::InitState()
{
    const CMaze::GhostStart &start = m_pMaze->m_GhostStarts[m_nGhost];
    m_Tile = m_Next = start.m_Tile;
    m_nX = start.m_Place.x;
    m_nY = start.m_Place.y;
    SetNextDirection(start.m_nDirection);
    m_nDirection = m_nNextDirection;
    m_Step = m_NextStep;
    const std::vector<CMaze::Point> &pellets = m_pMaze->m_PowerPellets;
    if (pellets.empty())
        m_Rest = { NO_REST, NO_REST };
    else
        m_Rest = pellets[(size_t)NamcoWorksApi::Math::Rand::GenInt((int)pellets.size())];
}

// 0x2c2eb8: whether the maze has this many
bool CGhostAI::CanGetUpdate()
{
    return m_nGhost < CStageData::GetInstance()->m_nGhosts;
}

// no function of its own in the game
void CGhostAI::SetNextDirection(int direction)
{
    m_nNextDirection = direction;
    m_NextStep = CMaze::GetStep(direction);
}

// ---------------------------------------------------------------- in the maze

// 0x2c72ec: a step further, if it is time at the speed that goes for where and how it is
void CGhostAI::RunSingleMove()
{
    if (!CanGetUpdate() || m_eDead != DEAD_NOT || m_eHome != HOME_LEFT)
        return;
    m_pMaze->UpdateDifficultyFlags();
    CGameSettings *settings = m_pMaze->m_pSettings;
    CStageData *stage = CStageData::GetInstance();
    int speed = SPEED_NORMAL;
    if (CMaze::IsPlaceOf(stage->m_Slowdowns, m_Tile))
        speed = SPEED_SLOW;
    else if (CMaze::IsPlaceOf(stage->m_Speedups, m_Tile))
        speed = SPEED_FAST;
    else if (m_bPanic)
        speed = SPEED_PANIC;
    else if (m_nGhost == BLINKY && settings->m_bFewestPellets)
        speed = SPEED_ANGRIER;
    else if (m_nGhost == BLINKY && settings->m_bFewPellets)
        speed = SPEED_ANGRY;
    if ((settings->m_uStepBit & m_uSpeeds[speed]) != 0)
        Move();
}

// 0x2c71f4
void CGhostAI::Move()
{
    if (!CanGetUpdate())
        return;
    if (((m_Step.y == 0 ? m_nX : m_nY) & 7) == 4) {
        MoveMiddle();
        return;
    }
    m_nX = (m_nX + m_Step.x + CMaze::GetWidth()) % CMaze::GetWidth();
    m_nY = (m_nY + m_Step.y + CMaze::GetHeight()) % CMaze::GetHeight();
    m_Tile = CMaze::Pos2TilePos(m_nX, m_nY);
}

// part of 0x2c6edc: the next cell past an edge of the map is at the other edge, but where there is a wall it turns back
void CGhostAI::WrapNextTile(int &tile, int count, int directionAtFirst, int directionAtLast)
{
    if (0 <= tile && tile < count)
        return;
    int outside = tile < 0 ? -1 : count;
    tile = tile < 0 ? count - 1 : 0;
    if (!m_pMaze->IsThisTileAWall(m_Next.x, m_Next.y))
        return;
    tile = outside;
    m_bTurnRound = false;
    SetNextDirection(outside < 0 ? directionAtFirst : directionAtLast);
}

// 0x2c6edc: in the middle of a cell. The way out of it is known; the way out of the next one is chosen now.
void CGhostAI::MoveMiddle()
{
    WrapNextTile(m_Next.x, CMaze::GetMapColumns(), CStageData::DIRECTION_LEFT, CStageData::DIRECTION_RIGHT);
    WrapNextTile(m_Next.y, CMaze::GetMapRows(), CStageData::DIRECTION_DOWN, CStageData::DIRECTION_UP);
    bool tunnel = CMaze::CheckWrapAround(m_Next.x, m_Next.y) != 0;
    if (m_bTurnRound) {
        m_bTurnRound = false;
        SetNextDirection(m_nDirection ^ 2);
    }
    m_nDirection = m_nNextDirection;
    m_Step = m_NextStep;
    m_Next = { m_Next.x + m_Step.x, m_Next.y + m_Step.y };
    m_nX = (m_nX + m_Step.x + CMaze::GetWidth()) % CMaze::GetWidth();
    m_nY = (m_nY + m_Step.y + CMaze::GetHeight()) % CMaze::GetHeight();
    m_Tile = CMaze::Pos2TilePos(m_nX, m_nY);
    if (!m_bPanic) {
        GhostMoveInNormalState();
    } else if (!tunnel && m_eDead == DEAD_NOT) {
        int back = m_bReturnToView ? m_pMaze->FindWayIntoView(m_Next, false) : -1;
        SetNextDirection(back != -1 ? back : m_pMaze->CalcRandomPath(m_Next, m_nNextDirection));
    } else if (!tunnel) {
        SetNextDirection(m_pMaze->CalcPath(m_Next, m_nNextDirection, m_pMaze->m_GhostStarts[BLINKY].m_Tile, false, m_WaysTaken));
    }
}

// 0x2c9070: to its resting place or, most of the time, after her: Blinky to where she is, Pinky four cells ahead of her,
// Inky to the other side of the place two cells ahead of her, as seen from Blinky, and Clyde to her, until he is near
void CGhostAI::GhostMoveInNormalState()
{
    int left = CMaze::GetMapColumns() - 3;
    int bottom = CMaze::GetMapRows() - 2;
    const CMaze::Point corners[COUNT] = {{4, -2}, {left, -2}, {4, bottom}, {left, bottom}};
    CGameSettings *settings = m_pMaze->m_pSettings;
    const CPuckmanAI &puckman = settings->m_Puckman;
    CMaze::Point target = { puckman.m_nTileX, puckman.m_nTileY };
    bool canRest = CProgressData::GetInstance()->GetStage(settings->m_nLevel).m_bRestMode;
    bool rests = canRest && settings->m_nChange % 2 == 0 && !(m_nGhost == BLINKY && settings->m_bFewPellets);
    if (m_nGhost == CLYDE && canRest && CMaze::Distance2(m_Next, target) < 64)
        rests = true;
    if (rests) {
        target = m_Rest.x == NO_REST ? corners[m_nGhost] : m_Rest;
    } else if (m_nGhost == PINKY) {
        target = { target.x + puckman.m_nStepX * 4, target.y + puckman.m_nStepY * 4 };
    } else if (m_nGhost == INKY) {
        const CMaze::Point &blinky = settings->m_pGhosts[BLINKY].m_Next;
        target = { (target.x + puckman.m_nStepX * 2) * 2 - blinky.x, (target.y + puckman.m_nStepY * 2) * 2 - blinky.y };
    }
    // new: a script can change the target, or choose; else one that is not seen comes back first
    CMaze::Point usual = target;
    int way = Scripts::ChooseWay(m_nGhost, m_Next, m_nNextDirection, target);
    if (way == -1 && m_bReturnToView && target.x == usual.x && target.y == usual.y)
        way = m_pMaze->FindWayIntoView(m_Next, true);
    SetNextDirection(way != -1 ? way : m_pMaze->CalcPath(m_Next, m_nNextDirection, target, true, nullptr));
}

// ---------------------------------------------------------------- the nest

// 0x2cb668: the eyes, in every step: to the door, through it, and Inky's and Clyde's to their sides of the nest
void CGhostAI::MoveWhenKilled()
{
    const CMaze::GhostStart &door = m_pMaze->m_GhostStarts[BLINKY];
    switch (m_eDead) {
    case DEAD_TO_DOOR:
        Move();
        if (m_nX == door.m_Place.x && m_nY == door.m_Place.y)
            m_eDead = DEAD_INTO_NEST;
        break;
    case DEAD_INTO_NEST:
        m_nY = m_nY + 1;
        m_nDirection = m_nNextDirection = CStageData::DIRECTION_DOWN;
        if (m_nY != m_pMaze->m_nNestBottom)
            break;
        if (m_nGhost == INKY)
            m_eDead = DEAD_TO_LEFT;
        else if (m_nGhost == CLYDE)
            m_eDead = DEAD_TO_RIGHT;
        else
            BackHome();
        break;
    case DEAD_TO_LEFT:
    case DEAD_TO_RIGHT:
        m_nDirection = m_nNextDirection = m_eDead == DEAD_TO_LEFT ? CStageData::DIRECTION_LEFT : CStageData::DIRECTION_RIGHT;
        m_nX = m_nX + CMaze::GetStep(m_nDirection).x;
        if (m_nX == m_pMaze->m_GhostStarts[m_nGhost].m_Place.x)
            BackHome();
        m_eHome = HOME_TO_MIDDLE;
        break;
    }
}

// parts of 0x2cb668: a monster again
void CGhostAI::BackHome()
{
    const CMaze::GhostStart &start = m_pMaze->m_GhostStarts[m_nGhost == BLINKY ? (int)PINKY : m_nGhost];
    m_Tile = m_Next = start.m_Tile;
    m_eDead = DEAD_NOT;
    m_eHome = HOME_WAITS;
    m_bPanic = false;
    CBridge::GetInstance()->m_pGameLoop->PostEyesSound();
}

// 0x2c75f0: up and down until it is its turn, then to the middle and through the door
void CGhostAI::MoveAtHome()
{
    if (!CanGetUpdate() || m_eHome == HOME_LEFT)
        return;
    if (m_eHome == HOME_THROUGH_DOOR || (m_eHome == HOME_WAITS && m_nGhost == BLINKY)) {
        GhostExitHomeAction();
    } else if (m_eHome == HOME_WAITS) {
        if (m_nY == m_pMaze->m_nNestTop || m_nY == m_pMaze->m_nNestBottom)
            SetNextDirection(m_nDirection ^ 2);
        m_nDirection = m_nNextDirection;
        m_nX = m_nX + m_NextStep.x;
        m_nY = m_nY + m_NextStep.y;
    } else if (m_nGhost == INKY || m_nGhost == CLYDE) {
        m_nDirection = m_nNextDirection = m_nGhost == INKY ? CStageData::DIRECTION_RIGHT : CStageData::DIRECTION_LEFT;
        m_nX = m_nX + CMaze::GetStep(m_nDirection).x;
        if (m_nX == m_pMaze->m_GhostStarts[BLINKY].m_Place.x)
            m_eHome = HOME_THROUGH_DOOR;
    }
}

// 0x2c7568: up to Blinky's first place, and on as he does
void CGhostAI::GhostExitHomeAction()
{
    const CMaze::GhostStart &door = m_pMaze->m_GhostStarts[BLINKY];
    m_nY = m_nY - 1;
    m_nDirection = m_nNextDirection = CStageData::DIRECTION_UP;
    if (m_nY != door.m_Place.y)
        return;
    m_Next = door.m_Tile;
    m_Step = m_NextStep = CMaze::GetStep(CStageData::DIRECTION_LEFT);
    m_nDirection = m_nNextDirection = door.m_nDirection;
    m_eHome = HOME_LEFT;
}

// new: into another cell of the maze, to go on from there. False when it cannot be there.
bool CGhostAI::PlaceAt(CMaze::Point tile)
{
    if (!CanGetUpdate() || m_eDead != DEAD_NOT || m_eHome != HOME_LEFT || m_pMaze->IsThisTileAWall(tile.x, tile.y))
        return false;
    int way = m_nDirection;
    for (int i = 0; i < 4 && m_pMaze->IsThisTileAWall(tile.x + CMaze::GetStep(way).x, tile.y + CMaze::GetStep(way).y); i++)
        way = (way + 1) % 4;
    // just past the middle, so that it can always turn round to where it was put
    m_nDirection = way;
    m_Step = CMaze::GetStep(way);
    m_Tile = tile;
    m_Next = { tile.x + m_Step.x, tile.y + m_Step.y };
    m_nX = tile.x * 8 + 4 + m_Step.x;
    m_nY = tile.y * 8 + 4 + m_Step.y;
    SetNextDirection(m_pMaze->CalcRandomPath(m_Next, way));
    m_bTurnRound = false;
    return true;
}

// ---------------------------------------------------------------- drawing

// 0x40c66c, with CMaze's SetGhostsColors (0x2c562c): blue turns to white and back before its time is over. The one just
// caught is its score. (In the game the pictures change every fourth frame, which goes by the speed of the device; here
// they change by the time the game counts for it.)
void CGhostAI::Draw()
{
    static const char *const names[COUNT] = {"BLINKY_", "PINKY_", "INKY_", "CLYDE_"};
    static const char *const directions[] = {"RIGHT", "DOWN", "LEFT", "UP"};
    static const float BLINK_STEPS = 232.56f;
    CGameSettings *settings = m_pMaze->m_pSettings;
    CBridge *bridge = CBridge::GetInstance();
    if (!CanGetUpdate() || Effects::IsHidden(m_nGhost) || m_nX < 10 || CMaze::GetWidth() - 10 <= m_nX)
        return;
    CMaze::Point place = CMaze::WorldToScreenCoordinates(m_nX, m_nY);
    if (m_eDead == DEAD_NOT && settings->m_nKillPhase != 0 && settings->m_nKiller == m_nGhost + 1) {
        bridge->m_pGameLoop->DrawScore(place.x, place.y, Scripts::m_nCaughtPoints, CGameLoop::DIGITS_BLUE);
        return;
    }
    if (m_eDead == DEAD_NOT && !m_bPanic && Effects::DrawDisguise(m_nGhost, m_nNextDirection, settings->m_nGhostFrame, place.x, place.y))
        return;
    std::string name;
    if (m_eDead != DEAD_NOT) {
        name = std::string("EYES_") + directions[m_nNextDirection];
    } else if (m_bPanic) {
        int blinks = settings->m_nLevel == 14 ? 5 : 9;      // 0x4af800
        int left = settings->m_nPowerLeft;
        bool white = 0 < left && (float)left < BLINK_STEPS && left / (int)(BLINK_STEPS / (float)blinks) % 2 == 0;
        name = white ? "WHITEGHOST_ANIM_1" : "BLUEGHOST_ANIM_1";
    } else {
        name = std::string(names[m_nGhost]) + directions[m_nNextDirection] + "_1";
    }
    int frame = bridge->m_pObjects->GetFrameByName(name.c_str());
    if (m_eDead == DEAD_NOT)
        frame += settings->m_nGhostFrame;
    bridge->m_pObjects->PaintFrame(frame, place.x, place.y, 0);
}
