// CStageData (libfmk.so, arm64): the current maze in the form the game plays it: a map of walls, roads and pellets, and
// the places that matter to the characters.
#pragma once
#include <vector>

class Maze;

// which half cells to add to a cell's corner for a character's place
enum TILE_ALIGN_FLAGS {
    TILE_ALIGN_NONE = 0,
    TILE_ALIGN_X = 1,
    TILE_ALIGN_Y = 2,
    TILE_ALIGN_XY = 3
};

class CStageData
{
public:
    // the characters' directions
    enum { DIRECTION_RIGHT = 0, DIRECTION_DOWN = 1, DIRECTION_LEFT = 2, DIRECTION_UP = 3 };

    struct Place
    {
        short x, y;     // a cell
        int m_eAlign;   // TILE_ALIGN_FLAGS
    };

    struct NoTurn
    {
        short x, y;
        short m_nDirection;
    };

    struct Trigger
    {
        short x, y;
        short m_nNumber;
    };

    int m_nColumns;                                     // 0x00
    int m_nRows;                                        // 0x01
    int m_nGhosts;                                      // 0x02
    std::vector<std::vector<unsigned char>> m_Tiles;    // 0x08: the rows; CProgressData's TILE_ values
    int m_PelletColors[4];                              // 0x38: as Maze's
    Place m_Fruit;                                      // 0x48
    Place m_Texts[5];                                   // 0x50 and 0x64: by CellObject's texts; the nest's corners are 3 and 4
    Place m_Pacman;                                     // 0x78
    int m_nPacmanDirection;                             // 0x80
    Place m_NestDoor;                                   // 0x82: its left half, below Blinky's start
    int m_nBlinkyDirection;                             // 0x86
    std::vector<Place> m_NoTurnStraight;                // 0x88: where ghosts do not turn up
    std::vector<Place> m_Slowdowns;                     // 0xb8: the tunnels, where they are slower
    std::vector<Place> m_Speedups;                      // 0xe8
    std::vector<NoTurn> m_NoTurns;                      // 0x118
    std::vector<Trigger> m_Triggers;                    // 0x148 and 0x178

    static CStageData *m_pInstance;

    CStageData();
    ~CStageData();
    static CStageData *GetInstance();
    void ImportDataFromMaze(const Maze &maze);

private:
    static int GetDataDirection(int direction);
    static Place GetData(int x, int y, int subposition);
    static void AddWithTunnel(std::vector<Place> &places, int x, int y);
};
