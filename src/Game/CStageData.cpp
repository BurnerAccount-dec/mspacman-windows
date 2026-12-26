// CStageData, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CStageData.h"
#include "Game/CProgressData.h"
#include "Game/Maze.h"

CStageData *CStageData::m_pInstance;

// 0x41ed5c. (The game also has the arcade's first maze built in, until it reads one.)
CStageData::CStageData()
    : m_nColumns(28), m_nRows(31), m_nGhosts(4), m_PelletColors{-1, -1, -1, -1}, m_Fruit{13, 17, TILE_ALIGN_Y},
      m_Texts{{13, 17, TILE_ALIGN_Y}, {13, 17, TILE_ALIGN_Y}, {13, 11, TILE_ALIGN_Y}, {0, 0, TILE_ALIGN_Y}, {0, 0, TILE_ALIGN_Y}},
      m_Pacman{13, 23, TILE_ALIGN_Y}, m_nPacmanDirection(DIRECTION_LEFT), m_NestDoor{13, 12, TILE_ALIGN_NONE},
      m_nBlinkyDirection(DIRECTION_LEFT)
{
    m_pInstance = this;
}

// 0x41f058
CStageData::~CStageData()
{
    m_pInstance = nullptr;
}

// 0x2c2ea8
CStageData *CStageData::GetInstance()
{
    return m_pInstance;
}

// 0x2c2df8: from CellObject's
int CStageData::GetDataDirection(int direction)
{
    static const int directions[] = { DIRECTION_LEFT, DIRECTION_RIGHT, DIRECTION_UP, DIRECTION_DOWN };
    return directions[direction];
}

// 0x2c2e1c: a part of a cell as a cell and the half cells to add
CStageData::Place CStageData::GetData(int x, int y, int subposition)
{
    static const struct { int x, y, align; } places[] = {
        { -1, 0, TILE_ALIGN_NONE }, { 0, 0, TILE_ALIGN_NONE },  // the top's corners
        { -1, 1, TILE_ALIGN_NONE }, { 0, 1, TILE_ALIGN_NONE },  // the bottom's
        { 0, 0, TILE_ALIGN_X }, { 0, 1, TILE_ALIGN_X },         // the middle of the top and the bottom
        { -1, 0, TILE_ALIGN_Y }, { 0, 0, TILE_ALIGN_Y },        // and of the left and the right
        { 0, 0, TILE_ALIGN_XY },
    };
    Place place = { (short)(x + places[subposition].x), (short)(y + places[subposition].y), places[subposition].align };
    return place;
}

// parts of ImportDataFromMaze in the game: at the maze's sides the tunnel goes on for two cells outside
void CStageData::AddWithTunnel(std::vector<Place> &places, int x, int y)
{
    places.push_back({ (short)x, (short)y, TILE_ALIGN_NONE });
    if (x != 0 && x != 27)
        return;
    int outward = x == 0 ? -1 : 1;
    places.push_back({ (short)(x + outward), (short)y, TILE_ALIGN_NONE });
    places.push_back({ (short)(x + outward * 2), (short)y, TILE_ALIGN_NONE });
}

// 0x41e4e0
void CStageData::ImportDataFromMaze(const Maze &maze)
{
    enum { NEST_TOP_LEFT = 37, NEST_BOTTOM_RIGHT = 41, NEST_ROAD = 49 };    // tiles
    static const unsigned char pellets[] = {
        CProgressData::TILE_PELLET, CProgressData::TILE_POWER_PELLET, CProgressData::TILE_FAT_PELLET, CProgressData::TILE_FAST_PELLET,
    };
    m_nColumns = maze.m_nWidth;
    m_nRows = maze.m_nHeight;
    m_nGhosts = maze.m_nGhosts;
    for (int i = 0; i < 4; i++)
        m_PelletColors[i] = maze.m_PelletColors[i].GetARGB();
    m_NoTurnStraight.clear();
    m_Slowdowns.clear();
    m_Speedups.clear();
    m_NoTurns.clear();
    m_Triggers.clear();
    m_Tiles.resize(maze.m_Cells.size());
    for (size_t row = 0; row < maze.m_Cells.size(); row++) {
        m_Tiles[row].resize(maze.m_Cells[row].size());
        for (size_t column = 0; column < maze.m_Cells[row].size(); column++) {
            const Cell &cell = maze.m_Cells[row][column];
            int x = (int)column;
            int y = (int)row;
            unsigned char &tile = m_Tiles[row][column];
            bool road = cell.m_nTile == 0 || cell.m_nTile == NEST_ROAD;
            tile = road ? CProgressData::TILE_ROAD : CProgressData::TILE_WALL;
            if (cell.m_nTile == NEST_TOP_LEFT)
                m_Texts[3] = GetData(x, y, CellObject::CENTER);
            if (cell.m_nTile == NEST_BOTTOM_RIGHT)
                m_Texts[4] = GetData(x, y, CellObject::CENTER);
            if (!road)
                continue;
            for (const CellObject &object : cell.m_Objects) {
                Place place = { (short)x, (short)y, TILE_ALIGN_NONE };
                switch (object.m_eType) {
                case CellObject::PELLET:
                case CellObject::POWER_PELLET:
                case CellObject::FAT_PELLET:
                case CellObject::FAST_PELLET:
                    tile = pellets[object.m_eType];
                    break;
                case CellObject::BONUS_FRUIT:
                    tile = CProgressData::TILE_BONUS_FRUIT;
                    break;
                case CellObject::PACMAN:
                    m_Pacman = GetData(x, y, object.m_eSubposition);
                    m_nPacmanDirection = GetDataDirection(object.m_eStartDirection);
                    break;
                case CellObject::FRUIT:
                    m_Fruit = GetData(x, y, object.m_eSubposition);
                    break;
                case CellObject::NO_TURN:
                    m_NoTurns.push_back({ place.x, place.y, (short)GetDataDirection(object.m_eDirection) });
                    break;
                case CellObject::SLOWDOWN:
                    AddWithTunnel(m_Slowdowns, x, y);
                    break;
                case CellObject::SPEEDUP:
                    AddWithTunnel(m_Speedups, x, y);
                    break;
                case CellObject::TEXT:
                    if (object.m_eText < 5)
                        m_Texts[object.m_eText] = GetData(x, y, object.m_eSubposition);
                    break;
                case CellObject::GHOST_BLINKY:
                    m_NestDoor = { place.x, (short)(y + 1), TILE_ALIGN_NONE };
                    m_nBlinkyDirection = GetDataDirection(object.m_eStartDirection);
                    break;
                case CellObject::NO_TURN_STRAIGHT:
                    m_NoTurnStraight.push_back(place);
                    break;
                case CellObject::TRIGGER:
                    if (object.m_nTrigger != -1)
                        m_Triggers.push_back({ place.x, place.y, (short)object.m_nTrigger });
                    break;
                }
            }
        }
    }
}
