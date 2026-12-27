// CMaze, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CMaze.h"
#include "Game/Achievements.h"
#include "Game/CBridge.h"
#include "Game/CFruitAI.h"
#include "Game/Camera.h"
#include "Game/CGhostAI.h"
#include "Game/CProgressData.h"
#include "Game/GamePage.h"
#include "Game/MazeWidget.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/SoundLoader.h"
#include "Mods/Effects.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorksApi/Math/Utils.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>

using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Color;

enum { GHOST_FRAME_TIME = 134 };

// 0x419014
CMaze::CMaze(CGameSettings *settings) : m_pSettings(settings), m_nPellets(0), m_GhostStarts(), m_nNestTop(0), m_nNestBottom(0),
      m_bPowerPelletsShown(true), m_nSiren(0), m_nSirenStep(0), m_nNextSiren(0)
{
    memset(m_Map, CProgressData::TILE_WALL, sizeof(m_Map));
}

// ---------------------------------------------------------------- places

// new: by the size of the maze that is played
int CMaze::GetMapColumns()
{
    return CStageData::GetInstance()->m_nColumns + 4;
}

int CMaze::GetMapRows()
{
    return CStageData::GetInstance()->m_nRows + 4;
}

int CMaze::GetMapSize()
{
    return GetMapColumns() * GetMapRows();
}

int CMaze::GetWidth()
{
    return GetMapColumns() * 8;
}

int CMaze::GetHeight()
{
    return GetMapRows() * 8;
}

// 0x2c58d0: from a cell of the maze's file
CMaze::Point CMaze::EditorTile2GameTile(int x, int y)
{
    return { GetMapColumns() - 3 - x, y + 2 };
}

// 0x2c5e10
CMaze::Point CMaze::VRAM2TilePos(int index)
{
    int rows = GetMapRows();
    return { index / rows, index % rows };
}

// 0x2c5948: a place past an edge comes in at the other
int CMaze::TilePos2VRAM(int x, int y)
{
    int columns = GetMapColumns();
    int rows = GetMapRows();
    return (y + rows) % rows + (x + columns) % columns * rows;
}

// 0x2c5e28: the middle of the cell
CMaze::Point CMaze::VRAM2ScreenCoordinates(int index)
{
    CBridge *bridge = CBridge::GetInstance();
    Point tile = VRAM2TilePos(index);
    int size = bridge->m_nTileSize;
    int cameraX, cameraY;
    Camera::GetOffset(cameraX, cameraY);
    return { bridge->m_nMazeX + (GetMapColumns() - 3 - tile.x) * size + (size + 1) / 2 - cameraX,
             bridge->m_nMazeY + (tile.y - 2) * size + (size + 1) / 2 - cameraY };
}

// 0x2c58e8: the cell a character's place is in
CMaze::Point CMaze::Pos2TilePos(int x, int y)
{
    return { x / 8, y / 8 };
}

// 0x2c5900, with EditorTile2GameTile: a character's place, from one of the stage's
CMaze::Point CMaze::GetPosition(const CStageData::Place &place)
{
    Point tile = EditorTile2GameTile(place.x, place.y);
    return { tile.x * 8 + ((place.m_eAlign & TILE_ALIGN_X) != 0 ? 4 : 0), tile.y * 8 + ((place.m_eAlign & TILE_ALIGN_Y) != 0 ? 4 : 0) };
}

// 0x2c6244
CMaze::Point CMaze::WorldToScreenCoordinates(int x, int y)
{
    CBridge *bridge = CBridge::GetInstance();
    int size = bridge->m_nTileSize;
    int cameraX, cameraY;
    Camera::GetOffset(cameraX, cameraY);
    return { bridge->m_nMazeX + (GetWidth() - 16 - x) * size / 8 - cameraX, bridge->m_nMazeY - size + (y - 8) * size / 8 - cameraY };
}

// 0x2c5efc: whether a cell is outside of the maze, in a tunnel
int CMaze::CheckWrapAround(int x, int y)
{
    return (x < 2 || GetMapColumns() - 3 < x ? WRAP_X : 0) | (y < 2 || GetMapRows() - 3 < y ? WRAP_Y : 0);
}

// 0x4af4d0: a step to that side
CMaze::Point CMaze::GetStep(int direction)
{
    static const Point steps[4] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
    return steps[direction];
}

// 0x2c5850: the square of how far they are from each other
int CMaze::Distance2(Point a, Point b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}

// no function of its own in the game
bool CMaze::IsPlaceOf(const std::vector<CStageData::Place> &places, Point tile)
{
    for (const CStageData::Place &place : places) {
        Point other = EditorTile2GameTile(place.x, place.y);
        if (other.x == tile.x && other.y == tile.y)
            return true;
    }
    return false;
}

// no function of its own in the game: the next cell of the map
int CMaze::GetNeighbor(int index, int direction)
{
    const int offsets[4] = {-GetMapRows(), 1, GetMapRows(), -1};
    return index + offsets[direction];
}

// no function of its own in the game
bool CMaze::IsWallBeside(int index, int direction)
{
    return m_pSettings->m_Vram[GetNeighbor(index, direction)] == CProgressData::TILE_WALL;
}

// 0x2c5978
bool CMaze::IsThisTileAWall(int x, int y)
{
    return m_pSettings->m_Vram[TilePos2VRAM(x, y)] == CProgressData::TILE_WALL;
}

// ---------------------------------------------------------------- the map

// 0x4184ac, with AddFruitTunnelItem (0x33b988): walls all around the stage's cells, but where a road leaves the maze it goes on for two
// cells. The monsters' first places are around the nest's door: above it, and three below it.
void CMaze::Init()
{
    CStageData *stage = CStageData::GetInstance();
    memset(m_Map, CProgressData::TILE_WALL, sizeof(m_Map));
    m_nPellets = 0;
    m_PowerPellets.clear();
    m_Tunnels.clear();
    auto open = [this](int x, int y) {
        Point tile = EditorTile2GameTile(x, y);
        m_Map[TilePos2VRAM(tile.x, tile.y)] = CProgressData::TILE_ROAD;
    };
    int lastColumn = stage->m_nColumns - 1;
    int lastRow = stage->m_nRows - 1;
    for (int x = 0; x <= lastColumn; x++) {
        for (int y = 0; y <= lastRow; y++) {
            unsigned char value = stage->m_Tiles[(size_t)y][(size_t)x];
            Point tile = EditorTile2GameTile(x, y);
            m_Map[TilePos2VRAM(tile.x, tile.y)] = value;
            if (CProgressData::IsPellet(value))
                m_nPellets = m_nPellets + 1;
            if (value == CProgressData::TILE_POWER_PELLET)
                m_PowerPellets.push_back(tile);
            if (value == CProgressData::TILE_WALL)
                continue;
            if (x == 0)
                m_Tunnels.push_back({ tile, CStageData::DIRECTION_RIGHT });
            if (x == lastColumn)
                m_Tunnels.push_back({ tile, CStageData::DIRECTION_LEFT });
            if (y == 0)
                m_Tunnels.push_back({ tile, CStageData::DIRECTION_DOWN });
            if (y == lastRow)
                m_Tunnels.push_back({ tile, CStageData::DIRECTION_UP });
            for (int i = 1; i <= 2; i++) {
                if (x == 0)
                    open(-i, y);
                if (x == lastColumn)
                    open(lastColumn + i, y);
                if (y == 0)
                    open(x, -i);
                if (y == lastRow)
                    open(x, lastRow + i);
            }
        }
    }
    static const struct { int x, y, direction; } starts[4] = {  // 0x4af4e0 (ghostDefaultInitData)
        {0, -1, CStageData::DIRECTION_LEFT}, {0, 2, CStageData::DIRECTION_DOWN}, {2, 2, CStageData::DIRECTION_UP}, {-2, 2, CStageData::DIRECTION_UP}
    };
    Point door = EditorTile2GameTile(stage->m_NestDoor.x, stage->m_NestDoor.y);
    for (int i = 0; i < 4; i++) {
        Point tile = { door.x + starts[i].x, door.y + starts[i].y };
        m_GhostStarts[i] = { tile, { tile.x * 8, tile.y * 8 + 4 }, starts[i].direction };
    }
    m_GhostStarts[CGhostAI::BLINKY].m_nDirection = stage->m_nBlinkyDirection;
    m_nNestTop = m_GhostStarts[CGhostAI::PINKY].m_Tile.y * 8;
    m_nNestBottom = m_nNestTop + 8;
    for (int i = 0; i < CGhostAI::COUNT; i++)
        m_pSettings->m_pGhosts[i].Init(i, this);
    m_pSettings->m_pFruit->Init(this);
}

// 0x2c6314
void CMaze::ClearVRAM()
{
    memset(m_pSettings->m_Vram, CProgressData::TILE_ROAD, sizeof(m_pSettings->m_Vram));
}

// 0x2c6350: the walls
void CMaze::DrawGameLevel()
{
    for (int i = 0; i < GetMapSize(); i++) {
        if (m_Map[i] == CProgressData::TILE_WALL)
            m_pSettings->m_Vram[i] = CProgressData::TILE_WALL;
    }
}

// 0x2c65c4: all the stage's pellets, and the first siren again
void CMaze::InitPellets()
{
    m_pSettings->m_nPellets = m_nPellets;
    m_nSiren = 0;
    m_nSirenStep = m_nNextSiren = m_nPellets / 5;
    for (int i = 0; i < GetMapSize(); i++) {
        bool pellet = CProgressData::IsPellet(m_Map[i]);
        m_pSettings->m_PlayerPellets[i] = pellet ? m_Map[i] : (unsigned char)CProgressData::TILE_ROAD;
        if (pellet)
            m_pSettings->m_Vram[i] = m_Map[i];
    }
}

// 0x2c66b8, with ClearLevelPellets: only the pellets that are left
void CMaze::DrawPlayerPellets()
{
    for (int i = 0; i < GetMapSize(); i++) {
        if (m_Map[i] != CProgressData::TILE_WALL)
            m_pSettings->m_Vram[i] = m_pSettings->m_PlayerPellets[i];
    }
}

// 0x2c5718: which pellets are left, for the next life
void CMaze::SavePelletsConfiguration()
{
    for (int i = 0; i < GetMapSize(); i++) {
        unsigned char &pellet = m_pSettings->m_PlayerPellets[i];
        bool grown = pellet == CProgressData::TILE_PELLET && m_pSettings->m_Vram[i] == CProgressData::TILE_FAT_PELLET;
        if (m_Map[i] != CProgressData::TILE_WALL && !grown)      // scripts can put pellets on any road; what a bonus item did is undone
            pellet = m_pSettings->m_Vram[i];
    }
}

// ---------------------------------------------------------------- the monsters' ways

// part of 0x2c59ac: whether a cell is not to be entered in this direction
bool CMaze::IsNoTurn(Point tile, int direction)
{
    for (const CStageData::NoTurn &noTurn : CStageData::GetInstance()->m_NoTurns) {
        Point place = EditorTile2GameTile(noTurn.x, noTurn.y);
        if (place.x == tile.x && place.y == tile.y && noTurn.m_nDirection == direction)
            return true;
    }
    return false;
}

// 0x2c59ac: the direction that leads nearest to the target from the next cell on, as the crow flies; never back, unless
// there is no other. Some cells are not to be entered from one side, except by the eyes. Those avoid what they took before.
int CMaze::CalcPath(Point from, int direction, Point to, bool checkNoTurns, unsigned char *waysTaken)
{
    enum { TAKEN = 0x11800 };
    int best = direction ^ 2;
    int bestDistance = 0x23000;
    int index = TilePos2VRAM(from.x, from.y);
    for (int way = 0; way < 4; way++) {
        Point step = GetStep(way);
        Point next = { from.x + step.x, from.y + step.y };
        if (way == (direction ^ 2) || IsThisTileAWall(next.x, next.y))
            continue;
        if (checkNoTurns && IsNoTurn(next, way))
            continue;
        int distance = Distance2(next, to) + (waysTaken != nullptr && (waysTaken[index] >> way & 1) != 0 ? (int)TAKEN : 0);
        if (distance < bestDistance) {
            best = way;
            bestDistance = distance;
        }
    }
    if (waysTaken != nullptr)
        waysTaken[index] = (unsigned char)(waysTaken[index] | 1 << best);
    return best;
}

// 0x2c5c84: any direction but back. (The game takes its random numbers from the C library here.)
int CMaze::CalcRandomPath(Point from, int direction)
{
    int way = NamcoWorksApi::Math::Rand::GenInt(4);
    for (int i = 0; i < 4; i++) {
        Point step = GetStep(way);
        if (way != (direction ^ 2) && !IsThisTileAWall(from.x + step.x, from.y + step.y))
            return way;
        way = (way + 1) % 4;
    }
    return direction ^ 2;
}

// new: The first direction of the shortest way from a cell outside of the view into it, back too. -1 when the cell is seen, in
// a tunnel, where one goes on, and in a maze that does not scroll.
int CMaze::FindWayIntoView(Point from, bool checkNoTurns)
{
    auto isSeen = [](Point tile, float inside) { return Camera::IsCellSeen(GetMapColumns() - 3 - tile.x, tile.y - 2, inside); };
    if (!Camera::IsNeeded() || CheckWrapAround(from.x, from.y) != 0 || isSeen(from, -0.5f))
        return -1;
    std::vector<int> first((size_t)GetMapSize(), -1);
    std::vector<int> next(1, TilePos2VRAM(from.x, from.y));
    for (size_t i = 0; i < next.size(); i++) {
        Point tile = VRAM2TilePos(next[i]);
        for (int way = 0; way < 4; way++) {
            int index = TilePos2VRAM(tile.x + GetStep(way).x, tile.y + GetStep(way).y);
            Point there = VRAM2TilePos(index);
            if (index == next[0] || first[(size_t)index] != -1 || m_pSettings->m_Vram[index] == CProgressData::TILE_WALL ||
                (checkNoTurns && IsNoTurn(there, way)))
                continue;
            first[(size_t)index] = i == 0 ? way : first[(size_t)next[i]];
            if (isSeen(there, 1.0f))
                return first[(size_t)index];
            next.push_back(index);
        }
    }
    return -1;
}

// new: The first direction of the shortest way between two cells of the map, by the tunnels too, and its length: -1 for no way. It
// does not begin with the direction notFirst, and can keep away from the power pellets before its end.
int CMaze::FindWay(int from, int to, int &length, int notFirst, bool pastPower)
{
    std::vector<int> distance((size_t)GetMapSize(), -1);
    std::vector<int> next(1, to);       // from the end to the start
    distance[(size_t)to] = 0;
    length = from == to ? 0 : -1;
    for (size_t i = 0; i < next.size() && from != to; i++) {
        Point tile = VRAM2TilePos(next[i]);
        for (int direction = 0; direction < 4; direction++) {
            Point step = GetStep(direction);
            int index = TilePos2VRAM(tile.x - step.x, tile.y - step.y);
            unsigned char cell = m_pSettings->m_Vram[index];
            if (index == from && direction != notFirst) {
                length = distance[(size_t)next[i]] + 1;
                return direction;
            }
            if (index == from || distance[(size_t)index] != -1 || cell == CProgressData::TILE_WALL ||
                (!pastPower && cell == CProgressData::TILE_POWER_PELLET))
                continue;
            distance[(size_t)index] = distance[(size_t)next[i]] + 1;
            next.push_back(index);
        }
    }
    return -1;
}

// ---------------------------------------------------------------- the game

// 0x2c61f4: a stage from its beginning
void CMaze::InitPlayersLevelData()
{
    m_pSettings->m_nPelletsEaten = 0;
    m_pSettings->m_uFruitsShown = 0;
    m_pSettings->m_bAfterDeath = false;
    for (int &eaten : m_pSettings->m_nEatenFor)
        eaten = 0;
}

// 0x2c7a84
void CMaze::InitGameState()
{
    m_pSettings->m_Puckman.ResetState();
    m_pSettings->m_nPowerSteps = 0;
    m_pSettings->m_nPowerLeft = 0;
    for (int i = 0; i < CGhostAI::COUNT; i++)
        m_pSettings->m_pGhosts[i].ResetState();
    m_pSettings->m_nChange = 0;
    m_pSettings->m_nChangeTime = 0;
    m_pSettings->m_nGhostTime = 0;
    m_pSettings->m_nGhostFrame = 0;
    m_pSettings->m_bFewPellets = false;
    m_pSettings->m_bFewestPellets = false;
    m_pSettings->m_nWaitTime = 0;
    m_pSettings->m_nWaited = 0;
    m_pSettings->m_nEatenAfterDeath = 0;
    m_pSettings->m_nKiller = 0;
    m_pSettings->m_nGhostsEaten = 0;
    m_pSettings->m_nCaught = 0;
    m_pSettings->m_nKillPhase = 0;
    m_pSettings->m_bFruitShown = false;
}

// 0x2c8d60, with SetMovementBitPatterns (0x2c63d4), SetMovementOrientationChanges (0x2c64b0) and SetGhostsOutOfHomeCounters
// (0x2c6544): how fast everyone is in this stage, how long a power pellet works, when the monsters rest and when they leave
// the nest
void CMaze::SetDifficultySettings()
{
    // 0x4af820: normal, with a power pellet, and after a fast pellet
    static const unsigned int speeds[4][3] = {{0x55555555, 0x6ad76ad5, 0x6aeb575d},
                                              {0x6ad56ad5, 0x5ad6b5ad, 0x6ebbdd5d},
                                              {0x6d6d6d6d, 0x6d6d6d6d, 0xdbdbbded},
                                              {0x6ad56ad5, 0x6ad56ad5, 0xdbf7bdef}};
    // by CGhostAI's SPEED_
    static const unsigned int ghostSpeeds[4][6] = {{0x2aaa5555, 0x22222222, 0x6aeb575d, 0x24922492, 0x55555555, 0x6aaad555},
                                                   {0x6aaad555, 0x24489122, 0x6ebbdd5d, 0x24924925, 0x6ad56ad5, 0x5ad6b5ad},
                                                   {0x5ad6b5ad, 0x24922492, 0xdbdbbded, 0x25252525, 0x6d6d6d6d, 0x6db6db6d},
                                                   {0x5ad6b5ad, 0x24922492, 0xdbf7bdef, 0x24489122, 0x6d6d6d6d, 0x6db6db6d}};
    // 0x4af8b0: in sixtieths of a second. The last two of most rows never come.
    static const int changes[4][7] = {{420, 1620, 2040, 3240, 3540, 4740, 5040},
                                      {420, 1620, 2040, 3240, 3540, 65534, 65535},
                                      {300, 1500, 1800, 3000, 3300, 65534, 65535},
                                      {300, 1500, 1800, 3000, 3300, 65534, 65535}};
    static const int leaveAt[3][4] = {{0, 0, 30, 60}, {0, 0, 0, 50}, {0, 0, 0, 0}};     // 0x4af920
    static const int waitTimes[3] = {960, 840, 720};    // 0x4afa10
    // 0x4af980, 0x4af9f0: by the stage's difficulty, 0 to 20
    static const unsigned char speedRows[] = {0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3};
    static const unsigned char powerRows[] = {0, 1, 2, 3, 4, 1, 4, 4, 5, 1, 4, 5, 5, 6, 5, 6, 6, 6, 6, 6, 6};
    static const unsigned char leaveRows[] = {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2};
    static const unsigned char waitRows[] = {0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2};
    static const int powerSteps[] = {720, 600, 480, 360, 240, 120, 1};  // 0x4af9e0
    CProgressData *progress = CProgressData::GetInstance();
    int difficulty = progress->GetStage(m_pSettings->m_nLevel).m_nDifficulty;
    int row = speedRows[difficulty];
    for (int i = 0; i < 3; i++)
        m_pSettings->m_Puckman.m_uSpeeds[i] = speeds[row][i];
    for (int ghost = 0; ghost < CGhostAI::COUNT; ghost++) {
        for (int i = 0; i < CGhostAI::SPEEDS; i++)
            m_pSettings->m_pGhosts[ghost].m_uSpeeds[i] = ghostSpeeds[row][i];
        m_pSettings->m_nLeaveAt[ghost] = leaveAt[leaveRows[difficulty]][ghost];
    }
    for (int i = 0; i < 7; i++)
        m_pSettings->m_nChanges[i] = ((int)((float)(changes[row][i] << 4) * 0.96f) * progress->m_nChangeScale >> 8) * 16 * progress->m_nTimeScale >> 8;
    m_pSettings->m_nPowerSteps = (int)((float)powerSteps[powerRows[difficulty]] * 1.02f);
    m_pSettings->m_nWaitTime = (int)((float)waitTimes[waitRows[difficulty]] * 1.02f) * 16 * progress->m_nTimeScale >> 8;
}

// 0x2c7cd4
void CMaze::InitCharacterState()
{
    m_pSettings->m_Puckman.m_pMaze = this;
    m_pSettings->m_Puckman.InitState();
    for (int i = 0; i < CGhostAI::COUNT; i++)
        m_pSettings->m_pGhosts[i].InitState();
    m_pSettings->m_pFruit->InitState();
    m_pSettings->m_pGhosts[CGhostAI::BLINKY].m_eHome = CGhostAI::HOME_LEFT;
    Camera::GoToPlayer(*m_pSettings);
}

// 0x2c55a8: the power pellets blink
void CMaze::UpdatePowerPelletState(int ticks)
{
    m_pSettings->m_nBlinkTime = m_pSettings->m_nBlinkTime + ticks;
    if (m_pSettings->m_nBlinkTime < 167)
        return;
    m_pSettings->m_nBlinkTime = m_pSettings->m_nBlinkTime - 167;
    m_bPowerPelletsShown = !m_bPowerPelletsShown;
    if (m_bPowerPelletsShown)
        m_pSettings->m_uPaint |= CGameLoop::PAINT_POWER_PELLETS;
    else
        m_pSettings->m_uPaint &= ~CGameLoop::PAINT_POWER_PELLETS;
}

// 0x32cc98: a frame of the game. It goes on in steps, which are as long as the kind of game
// says, however long the frames are.
void CMaze::Run(int ticks)
{
    float stepTime = (float)CProgressData::GetInstance()->m_nStepTime * 1.25f;
    if (m_pSettings->m_nPelletsEaten == m_pSettings->m_nPellets) {
        m_pSettings->m_bFruitEaten = m_pSettings->m_bFruitEaten && !m_pSettings->m_bFruitShown;
        m_pSettings->m_nState = CGameLoop::STATE_CLEARED;
        return;
    }
    m_pSettings->m_Puckman.RunSingleFrame(ticks);
    if (m_pSettings->m_nState == CGameLoop::STATE_DEAD)
        return;
    if (!m_pSettings->m_Puckman.m_bDead && m_pSettings->m_nKiller == 0)
        m_pSettings->m_pFruit->RunSingleFrame(ticks);
    m_pSettings->m_nStepTime = m_pSettings->m_nStepTime + ticks * 16;
    while (stepTime < (float)m_pSettings->m_nStepTime) {
        if (m_pSettings->m_nPelletsEaten == m_pSettings->m_nPellets) {
            m_pSettings->m_bFruitEaten = m_pSettings->m_bFruitEaten && !m_pSettings->m_bFruitShown;
            m_pSettings->m_nState = CGameLoop::STATE_CLEARED;
            return;
        }
        RunSingleStep();
        m_pSettings->m_uStepBit = m_pSettings->m_uStepBit << 1;
        if (m_pSettings->m_uStepBit == 0)
            m_pSettings->m_uStepBit = 1;
        m_pSettings->m_nStepTime = m_pSettings->m_nStepTime - (int)stepTime;
        CheckForOrientationChange((int)stepTime);
    }
    if (!m_pSettings->m_Puckman.m_bDead) {      // 0x2c5530 (UpdateGhostAnimCounters)
        m_pSettings->m_nGhostTime = m_pSettings->m_nGhostTime + ticks;
        if (GHOST_FRAME_TIME <= m_pSettings->m_nGhostTime) {
            m_pSettings->m_nGhostTime = m_pSettings->m_nGhostTime - GHOST_FRAME_TIME;
            m_pSettings->m_nGhostFrame = m_pSettings->m_nGhostFrame ^ 1;
        }
    } else if (m_pSettings->m_Puckman.m_eDeath != CPuckmanAI::DEATH_WAITS) {
        m_pSettings->m_uPaint &= ~CGameLoop::PAINT_GHOSTS;
    }
    Camera::Update(*m_pSettings, ticks);
    UpdatePowerPelletState(ticks);
    UpdateSiren();
    m_pSettings->m_pFruit->CheckDisplayFruit();
    Scripts::OnFrame(ticks);
}

// part of 0x32cc98: a step of the game
void CMaze::RunSingleStep()
{
    CPuckmanAI &puckman = m_pSettings->m_Puckman;
    CGhostAI *ghosts = m_pSettings->m_pGhosts;
    SoundLoader *sounds = SoundLoader::GetInstance();
    if (!puckman.m_bDead) {
        if (m_pSettings->m_nCaught != 0) {
            CGhostAI &caught = ghosts[m_pSettings->m_nCaught - 1];
            caught.m_eDead = CGhostAI::DEAD_TO_DOOR;
            memset(caught.m_WaysTaken, 0, sizeof(caught.m_WaysTaken));
            m_pSettings->m_nCaught = 0;
        }
        for (int i = 0; i < CGhostAI::COUNT; i++)
            ghosts[i].MoveWhenKilled();
        if (m_pSettings->m_nKiller == 0) {
            CheckGhostHits();
            if (m_pSettings->m_nKiller == 0) {
                puckman.UpdateEatCycle();
                if (m_pSettings->m_bFruitShown)
                    m_pSettings->m_pFruit->RunSingleMove();
                puckman.RunSingleMove();
                for (int i = 0; i < CGhostAI::COUNT; i++)
                    ghosts[i].RunSingleMove();
                if (puckman.m_bPower) {
                    // its time stands still once all of them are caught
                    if (ghosts[0].m_bPanic || ghosts[1].m_bPanic || ghosts[2].m_bPanic || ghosts[3].m_bPanic)
                        m_pSettings->m_nPowerLeft = m_pSettings->m_nPowerLeft - 1;
                    else
                        sounds->StopSound(SoundLoader::SOUND_POWER);
                    if (m_pSettings->m_nPowerLeft == 0) {
                        for (int i = 0; i < CGhostAI::COUNT; i++)
                            ghosts[i].m_bPanic = ghosts[i].m_bPanic && ghosts[i].m_eDead != CGhostAI::DEAD_NOT;
                        puckman.m_bPower = false;
                        m_pSettings->m_nGhostsEaten = 0;
                        if (sounds->IsSoundPlaying(SoundLoader::SOUND_POWER)) {
                            sounds->StopSound(SoundLoader::SOUND_POWER);
                            PlaySiren();
                        }
                    }
                }
                CheckGhostsExitHome();
            }
        } else if (m_pSettings->m_nKillPhase == 0) {    // 0x2cada4 (GhostInitKillSubstate)
            CBridge::GetInstance()->m_pGameLoop->AddScheduledTask(CGameLoop::TASK_NEXT_KILL_PHASE, 1000);
            m_pSettings->m_nKillPhase = 1;
            sounds->StopEating();
            sounds->PlaySound(SoundLoader::SOUND_EAT_GHOST);
        } else if (m_pSettings->m_nKillPhase == 2) {    // 0x2cb860 (GhostEndKillSubstate)
            m_pSettings->m_nCaught = m_pSettings->m_nKiller;
            m_pSettings->m_nKiller = 0;
            m_pSettings->m_nKillPhase = 0;
            if (!sounds->IsSoundPlaying(SoundLoader::SOUND_EYES)) {
                sounds->StopSound(SoundLoader::SOUND_POWER);
                sounds->PlaySound(SoundLoader::SOUND_EYES);
            }
        }
    }

    // when she does not eat, the next one leaves after a while. (The game adds a whole frame's time in every step, so that it
    // goes by the speed of the device; here it is always as long as at 60 frames a second.)
    m_pSettings->m_nWaited = puckman.m_nEatenBefore == m_pSettings->m_nPelletsEaten ? m_pSettings->m_nWaited + 1000 / 60 : 0;
    if (m_pSettings->m_nWaitTime <= m_pSettings->m_nWaited) {
        m_pSettings->m_nWaited = 0;
        for (int i = CGhostAI::PINKY; i < CGhostAI::COUNT; i++) {
            if (ghosts[i].m_eHome == CGhostAI::HOME_WAITS) {
                ghosts[i].m_eHome = i == CGhostAI::PINKY ? CGhostAI::HOME_THROUGH_DOOR : CGhostAI::HOME_TO_MIDDLE;
                break;
            }
        }
    }
    if (m_pSettings->m_nKiller == 0 && (m_pSettings->m_uStepBit & 0x11111111) != 0) {
        for (int i = 0; i < CGhostAI::COUNT; i++)
            ghosts[i].MoveAtHome();
    }
}

// part of 0x32cc98: whether a monster has her, or she has it, when it is blue: in the same cell, or less than half a cell away
void CMaze::CheckGhostHits()
{
    CPuckmanAI &puckman = m_pSettings->m_Puckman;
    for (int i = CGhostAI::COUNT - 1; 0 <= i; i--) {
        CGhostAI &ghost = m_pSettings->m_pGhosts[i];
        if (ghost.m_eDead != CGhostAI::DEAD_NOT || !ghost.CanGetUpdate() || (ghost.m_eHome == CGhostAI::HOME_THROUGH_DOOR && ghost.m_bPanic))
            continue;
        bool sameTile = ghost.m_Tile.x == puckman.m_nTileX && ghost.m_Tile.y == puckman.m_nTileY;
        if (!sameTile && (3 < abs(ghost.m_nX - puckman.m_nX) || 3 < abs(ghost.m_nY - puckman.m_nY)))
            continue;
        m_pSettings->m_nKiller = i + 1;
        puckman.m_bDead = !ghost.m_bPanic;
        if (ghost.m_bPanic) {
            CatchGhost(i);
        } else {
            SoundLoader::GetInstance()->StopAllSounds();
        }
        break;
    }
}

// part of CheckGhostHits in the game
void CMaze::CatchGhost(int number)
{
    const std::vector<int> &scores = CProgressData::GetInstance()->m_GhostScores;
    UpdateScore(Scripts::OnMonsterCaught(number, scores[(size_t)std::min(m_pSettings->m_nGhostsEaten, 3)]));
    m_pSettings->m_nGhostsEaten = m_pSettings->m_nGhostsEaten + 1;
    if (1 < m_pSettings->m_nGhostsEaten)
        m_pSettings->m_nGhostRun = m_pSettings->m_nGhostRun + 1;
    Achievements::m_pKernelModuleInst->OnEatGhost(m_pSettings->m_nGhostsEaten);
}

// part of 0x32c0a0 (CheckForEatedItems): a power pellet. The monsters turn round, even in the late stages where it does
// not work any more.
void CMaze::StartPower()
{
    CGhostAI *ghosts = m_pSettings->m_pGhosts;
    m_pSettings->m_nPowerLeft = m_pSettings->m_nPowerSteps;
    bool works = m_pSettings->m_nPowerLeft != 0;
    if (works) {
        m_pSettings->m_Puckman.m_bPower = true;
        m_pSettings->m_nGhostsEaten = 0;
        StopSirens();
        if (!SoundLoader::GetInstance()->IsSoundPlaying(SoundLoader::SOUND_EYES))
            SoundLoader::GetInstance()->PlayIfSilent(SoundLoader::SOUND_POWER);
    }
    for (int i = 0; i < CGhostAI::COUNT; i++) {
        ghosts[i].m_bTurnRound = true;
        ghosts[i].m_bPanic = ghosts[i].m_bPanic || works;
    }
}

// 0x2c54c4: a pellet counts for the first monster that is still in the nest
void CMaze::CheckGhostsExitHomeCounters()
{
    if (m_pSettings->m_bAfterDeath) {
        m_pSettings->m_nEatenAfterDeath = m_pSettings->m_nEatenAfterDeath + 1;
        return;
    }
    const CGhostAI *ghosts = m_pSettings->m_pGhosts;
    if (ghosts[CGhostAI::CLYDE].m_eHome != CGhostAI::HOME_WAITS)
        return;
    int first = CGhostAI::CLYDE;
    if (ghosts[CGhostAI::INKY].m_eHome == CGhostAI::HOME_WAITS)
        first = ghosts[CGhostAI::PINKY].m_eHome == CGhostAI::HOME_WAITS ? (int)CGhostAI::PINKY : (int)CGhostAI::INKY;
    m_pSettings->m_nEatenFor[first] = m_pSettings->m_nEatenFor[first] + 1;
}

// part of 0x32cc98: those whose turn it is leave. After a life was lost, all pellets since then count together, until it was
// Clyde's turn.
void CMaze::CheckGhostsExitHome()
{
    CGhostAI *ghosts = m_pSettings->m_pGhosts;
    const CProgressData::Stage &stage = CProgressData::GetInstance()->GetStage(m_pSettings->m_nLevel);
    for (int i = CGhostAI::PINKY; i < CGhostAI::COUNT; i++) {
        if (ghosts[i].m_eHome != CGhostAI::HOME_WAITS)
            continue;
        bool leaves = m_pSettings->m_nLeaveAt[i] <= m_pSettings->m_nEatenFor[i];
        if (m_pSettings->m_bAfterDeath) {
            int eaten = m_pSettings->m_nEatenAfterDeath;
            leaves = i == CGhostAI::PINKY ? stage.m_nPinkyAfterDeath <= eaten : i == CGhostAI::INKY && stage.m_nInkyAfterDeath == eaten;
            if (i == CGhostAI::CLYDE && stage.m_nClydeAfterDeath == eaten) {
                m_pSettings->m_bAfterDeath = false;
                m_pSettings->m_nEatenAfterDeath = 0;
            }
        }
        if (leaves)
            ghosts[i].m_eHome = i == CGhostAI::PINKY ? CGhostAI::HOME_THROUGH_DOOR : CGhostAI::HOME_TO_MIDDLE;
    }
}

// 0x2c545c: Blinky gets faster when few pellets are left, but not while Pinky waits in the nest
void CMaze::UpdateDifficultyFlags()
{
    if (m_pSettings->m_pGhosts[CGhostAI::PINKY].m_eHome == CGhostAI::HOME_WAITS)
        return;
    const CProgressData::Stage &stage = CProgressData::GetInstance()->GetStage(m_pSettings->m_nLevel);
    int left = m_nPellets - m_pSettings->m_nPelletsEaten;
    m_pSettings->m_bFewPellets = m_pSettings->m_bFewPellets || left <= stage.m_nFewPellets;
    m_pSettings->m_bFewestPellets = m_pSettings->m_bFewestPellets || left <= stage.m_nFewestPellets;
}

// 0x2c57a0: the monsters rest and chase by turns, and turn round at each change. The time stands still with a power pellet.
void CMaze::CheckForOrientationChange(int time)
{
    if (m_pSettings->m_Puckman.m_bPower || m_pSettings->m_nChange == 7)
        return;
    m_pSettings->m_nChangeTime = m_pSettings->m_nChangeTime + time;
    if (m_pSettings->m_nChangeTime < m_pSettings->m_nChanges[m_pSettings->m_nChange] * 16)
        return;
    m_pSettings->m_nChange = m_pSettings->m_nChange + 1;
    for (int i = 0; i < CGhostAI::COUNT; i++)
        m_pSettings->m_pGhosts[i].m_bTurnRound = true;
}

// 0x2cc1e0: with an extra life at so many points
void CMaze::UpdateScore(int points)
{
    const CProgressData *progress = CProgressData::GetInstance();
    m_pSettings->m_nScore = m_pSettings->m_nScore + points;
    int first = progress->m_nExtraLifeScore;
    if ((m_pSettings->m_nExtraLives == 0 || progress->m_bMoreExtraLives) && 0 < first &&
        first + m_pSettings->m_nExtraLives * first <= m_pSettings->m_nScore) {
        m_pSettings->m_nExtraLives = m_pSettings->m_nExtraLives + 1;
        m_pSettings->m_nLives = m_pSettings->m_nLives + 1;
        SoundLoader::GetInstance()->PlaySound(SoundLoader::SOUND_EXTRA_LIFE);
        Scripts::OnExtraLife(m_pSettings->m_nLives);
    }
}

// 0x2cb3b8 (CGameLoop::PlaySiren): none while eyes are on their way home
void CMaze::PlaySiren()
{
    SoundLoader *sounds = SoundLoader::GetInstance();
    if (m_pSettings->m_Puckman.m_bDead || sounds->IsSoundPlaying(SoundLoader::SOUND_SIREN + m_nSiren))
        return;
    StopSirens();
    if (!sounds->IsSoundPlaying(SoundLoader::SOUND_EYES))
        sounds->PlaySound(SoundLoader::SOUND_SIREN + m_nSiren);
}

// no function of its own in the game
void CMaze::StopSirens()
{
    for (int i = 0; i < 5; i++)
        SoundLoader::GetInstance()->StopSound(SoundLoader::SOUND_SIREN + i);
}

// 0x2cb4ac: a faster one after each fifth of the pellets
void CMaze::UpdateSiren()
{
    if (m_pSettings->m_Puckman.m_bDead || m_pSettings->m_nPelletsEaten < m_nNextSiren || m_nSiren == 4)
        return;
    m_nSiren = m_nSiren + 1;
    m_nNextSiren = m_nNextSiren + m_nSirenStep;
    const CGhostAI *ghosts = m_pSettings->m_pGhosts;
    if (!ghosts[0].m_bPanic && !ghosts[1].m_bPanic && !ghosts[2].m_bPanic && !ghosts[3].m_bPanic)
        PlaySiren();
}

// ---------------------------------------------------------------- drawing

// no function of its own in the game
void CMaze::DrawPelletsOfKind(Renderer *renderer, unsigned char tile, int kind, const char *frame)
{
    if (Effects::IsHidden(Effects::DOTS))
        return;
    MomongaSprite *sprite = CBridge::GetInstance()->m_pPellets;
    int index = sprite->GetFrameByName(frame);
    renderer->SetColor(Color(CStageData::GetInstance()->m_PelletColors[kind]));
    for (int i = 0; i < GetMapSize(); i++) {
        if (m_pSettings->m_Vram[i] == tile) {
            Point place = VRAM2ScreenCoordinates(i);
            if (Camera::IsSeen(place.x, place.y, CBridge::GetInstance()->m_nTileSize))
                sprite->PaintFrame(index, place.x, place.y, 0);
        }
    }
    renderer->SetColor(Color(Color::WHITE));
}

// 0x40c418
void CMaze::DrawPellets(Renderer *renderer)
{
    DrawPelletsOfKind(renderer, CProgressData::TILE_PELLET, 0, "PELLET");
    DrawPelletsOfKind(renderer, CProgressData::TILE_FAT_PELLET, 2, "FAT_PELLET");
    DrawPelletsOfKind(renderer, CProgressData::TILE_FAST_PELLET, 3, "FAST_PELLET");
}

// 0x40c5e8: fruits in place of pellets; none of these stages has them
void CMaze::DrawBonusFruits()
{
    for (int i = 0; i < GetMapSize(); i++) {
        if (m_pSettings->m_Vram[i] == CProgressData::TILE_BONUS_FRUIT) {
            Point place = VRAM2ScreenCoordinates(i);
            CBridge::GetInstance()->m_pFruits->PaintFrame(m_pSettings->m_nFruitFrame, place.x, place.y, 0);
        }
    }
}

// 0x40c34c
void CMaze::DrawPowerPellets(Renderer *renderer)
{
    DrawPelletsOfKind(renderer, CProgressData::TILE_POWER_PELLET, 1, "POWER_PELLET");
}

// 0x40c8d0 and 0x40c95c: the blue ones, which are behind her, or the others, which are before her
void CMaze::DrawGhosts(bool panic)
{
    for (int i = CGhostAI::COUNT - 1; 0 <= i; i--) {
        if (m_pSettings->m_pGhosts[i].m_bPanic == panic)
            m_pSettings->m_pGhosts[i].Draw();
    }
}

// 0x40cffc: in the colours of the maze's picture that is shown
void CMaze::DrawNestDoor(Renderer *, bool closed, bool blink)
{
    CBridge *bridge = CBridge::GetInstance();
    const CStageData::Place &door = CStageData::GetInstance()->m_NestDoor;
    int cameraX, cameraY;
    Camera::GetOffset(cameraX, cameraY);
    GamePage *page = (GamePage *)PacManTEWindow::GetInstance()->GetGameInstance()->GetPageFromHistory(GamePage::CD);
    MazeWidget *widget = page == nullptr ? nullptr : blink ? page->m_pBlinkMazeWidget : page->m_pMazeWidget;
    if (widget != nullptr)
        widget->DrawNestDoor(bridge->m_nMazeX + door.x * bridge->m_nTileSize - cameraX, bridge->m_nMazeY + door.y * bridge->m_nTileSize - cameraY, closed);
}
