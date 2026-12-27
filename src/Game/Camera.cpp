// New, not in the game: see Camera.h.
#include "Game/Camera.h"
#include "Game/CBridge.h"
#include "Game/CStageData.h"
#include <algorithm>
#include <cmath>

float Camera::m_fColumn;
float Camera::m_fRow;
bool Camera::m_bFollows = true;
float Camera::m_fLookColumn;
float Camera::m_fLookRow;
int Camera::m_nTime = Camera::USUAL_TIME;
int Camera::m_nSteps = Camera::USUAL_STEPS;

bool Camera::IsNeeded()
{
    const CStageData *stage = CStageData::GetInstance();
    return COLUMNS < stage->m_nColumns || ROWS < stage->m_nRows;
}

// where the view is to be, so that she is in its middle
void Camera::GetTarget(const CGameSettings &game, float &column, float &row)
{
    // the map is turned, and has two cells of room around the maze
    float middleColumn = m_bFollows ? (float)(CStageData::GetInstance()->m_nColumns + 2) - (float)game.m_Puckman.m_nX / 8.0f : m_fLookColumn;
    float middleRow = m_bFollows ? (float)game.m_Puckman.m_nY / 8.0f - 2.0f : m_fLookRow;
    column = middleColumn - (float)COLUMNS / 2.0f;
    row = middleRow - (float)ROWS / 2.0f;
}

// It is seen to go from pixel to pixel of the maze, however large these are on the screen
float Camera::GetSeen(float place)
{
    return m_nSteps == 0 ? place : std::floor(place * (float)m_nSteps + 0.5f) / (float)m_nSteps;
}

// nothing outside of the maze is seen
float Camera::Limit(float place, int seen, int all)
{
    return std::max(0.0f, std::min((float)(all - seen), place));
}

// Each frame it goes a part of the way, and the longer the frame, the larger the part. It goes to
// where it would be without edges, so it does not slow down before one, but stops there at once. It leaves an edge slowly, as that place
// is near then. When a tunnel took her out of the view, it hurries.
void Camera::Update(const CGameSettings &game, int ticks)
{
    enum { HURRY = 2 };
    float column, row;
    GetTarget(game, column, row);
    bool seen = std::fabs(column - GetColumn()) < (float)COLUMNS / 2.0f + 1.0f && std::fabs(row - GetRow()) < (float)ROWS / 2.0f + 1.0f;
    float time = std::max(1.0f, (float)m_nTime / (seen ? 1.0f : (float)HURRY));
    float share = 1.0f - std::exp(-(float)ticks / time);
    m_fColumn = Limit(m_fColumn + (column - m_fColumn) * share, COLUMNS, CStageData::GetInstance()->m_nColumns);
    m_fRow = Limit(m_fRow + (row - m_fRow) * share, ROWS, CStageData::GetInstance()->m_nRows);
}

void Camera::GoToPlayer(const CGameSettings &game)
{
    m_bFollows = true;
    GetTarget(game, m_fColumn, m_fRow);
    m_fColumn = Limit(m_fColumn, COLUMNS, CStageData::GetInstance()->m_nColumns);
    m_fRow = Limit(m_fRow, ROWS, CStageData::GetInstance()->m_nRows);
}

void Camera::LookAt(float column, float row)
{
    m_bFollows = false;
    m_fLookColumn = column;
    m_fLookRow = row;
}

void Camera::FollowPlayer()
{
    m_bFollows = true;
}

void Camera::GetOffset(int &x, int &y)
{
    float size = (float)CBridge::GetInstance()->m_nTileSize;
    x = (int)std::lround(GetColumn() * size);
    y = (int)std::lround(GetRow() * size);
}

bool Camera::IsSeen(int x, int y, int room)
{
    const CBridge *bridge = CBridge::GetInstance();
    int size = bridge->m_nTileSize;
    return bridge->m_nMazeX - room < x && x < bridge->m_nMazeX + size * COLUMNS + room && bridge->m_nMazeY - room < y &&
           y < bridge->m_nMazeY + size * ROWS + room;
}

float Camera::GetColumn()
{
    return Limit(GetSeen(m_fColumn), COLUMNS, CStageData::GetInstance()->m_nColumns);
}

float Camera::GetRow()
{
    return Limit(GetSeen(m_fRow), ROWS, CStageData::GetInstance()->m_nRows);
}

bool Camera::IsCellSeen(int column, int row, float inside)
{
    float fromLeft = (float)column - GetColumn();
    float fromTop = (float)row - GetRow();
    return inside <= fromLeft && fromLeft <= (float)(COLUMNS - 1) - inside && inside <= fromTop && fromTop <= (float)(ROWS - 1) - inside;
}
