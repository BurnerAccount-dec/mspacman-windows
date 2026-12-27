// Maze (libfmk.so, arm64): a maze as its file has it: a grid of cells, each with a tile of its tileset and the objects in
// it (pellets, where the characters start, and so on), and the colours its picture and its pellets get.
#pragma once
#include "NamcoWorksApi/Types/Color.h"
#include "NamcoWorksApi/Types/String.h"
#include <vector>

class TiXmlElement;
namespace NamcoWorks { namespace System {
namespace Importers { namespace Momonga { class MomongaSprite; } }
namespace Rendering { class Renderer; }
} }

// The tiles of a maze's file, and the sprite with their pictures
class Tileset
{
public:
    struct Tile
    {
        int m_nCode;                            // 0x00: not used; a cell's number is the place in the list
        int m_nAnimation;                       // 0x04: in the sprite
        NamcoWorksApi::Types::String m_sName;   // 0x08
        NamcoWorksApi::Types::String m_sAnimation;  // 0x38
    };

    // a colour of the sprite, and what the maze has in its place
    struct ReplacePair
    {
        NamcoWorksApi::Types::Color m_Original;
        NamcoWorksApi::Types::Color m_Replacement;
    };

    int m_nTileSize;                                    // 0x00
    std::vector<Tile> m_Tiles;                          // 0x08
    std::vector<ReplacePair> m_Colors[2];               // 0x38: by MazeBlinkPhase
    NamcoWorks::System::Importers::Momonga::MomongaSprite *m_pSprite;   // 0x98

    Tileset();
    void Decorate();
};

// Which colours: a maze that was cleared blinks between them
enum MazeBlinkPhase {
    MAZE_NORMAL = 0,
    MAZE_BLINK = 1
};

struct CellObject
{
    enum Type {
        PELLET = 0,
        POWER_PELLET = 1,
        FAT_PELLET = 2,
        FAST_PELLET = 3,
        PACMAN = 4,
        FRUIT = 5,
        DOOR = 6,
        NO_TURN = 7,
        SLOWDOWN = 8,
        SPEEDUP = 9,
        TEXT = 10,
        GHOST_BLINKY = 11,
        GHOST_PINKY = 12,
        GHOST_INKY = 13,
        GHOST_CLYDE = 14,
        NO_TURN_STRAIGHT = 15,
        BONUS_FRUIT = 16,
        TRIGGER = 17
    };

    // which part of its cell it is on
    enum Subposition { TOP_LEFT, TOP_RIGHT, BOTTOM_LEFT, BOTTOM_RIGHT, CENTER_TOP, CENTER_BOTTOM, CENTER_LEFT, CENTER_RIGHT, CENTER };

    enum Direction { LEFT, RIGHT, UP, DOWN };

    int m_eType;            // 0x00
    int m_eStartDirection;  // 0x04: of Ms. Pac-Man and Blinky
    int m_eDirection;       // 0x08: of a NO_TURN
    int m_eSubposition;     // 0x0c
    int m_eText;            // 0x10: 1 READY, 0 CONGRATULATIONS, 2 PLAYER_ONE; 6 for none
    int m_nPairX;           // 0x14: where a DOOR leads
    int m_nPairY;           // 0x18
    int m_nTrigger;         // 0x1c

    explicit CellObject(int type);
};

struct Cell
{
    int m_nTile;                        // 0x00
    std::vector<CellObject> m_Objects;  // 0x08
};

class Maze
{
public:
    int m_nHeight;                                      // 0x00: in cells
    int m_nWidth;                                       // 0x04
    int m_nGhosts;                                      // 0x08
    NamcoWorksApi::Types::String m_sPattern;            // 0x10: the picture behind it; the original's mazes have none
    Tileset m_Tileset;                                  // 0x40
    NamcoWorksApi::Types::Color m_PelletColors[4];      // 0xe0: by CellObject's types
    std::vector<std::vector<Cell>> m_Cells;             // 0x110: the rows

    Maze();
    bool Load(const NamcoWorksApi::Types::String &fileName);
    void Decorate();
    void Render(NamcoWorks::System::Rendering::Renderer *renderer, int left = 0, int top = 0, int width = 0, int height = 0);

private:
    void LoadTiles(TiXmlElement *tiles);
    void LoadColors(TiXmlElement *phases);
    void LoadPelletColors(TiXmlElement *pellets);
    void LoadGrid(TiXmlElement *rows);
    void LoadObjects(TiXmlElement *types);
    void AddObject(int x, int y, const CellObject &object);
};
