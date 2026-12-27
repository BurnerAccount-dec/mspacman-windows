// CMaze (libfmk.so, arm64): the maze as a game uses it: a map laid out as the arcade machine's, turned by 90 degrees, with
// room around the maze's 28x31 cells. A cell is 8 units wide for the characters.
#pragma once
#include "Game/CGameSettings.h"
#include "Game/CStageData.h"

namespace NamcoWorks {
namespace Grin { class Appearance; }
namespace System { namespace Rendering { class Renderer; } }
}

struct MazeSuspendGameData;

class CMaze
{
public:
    struct Point
    {
        int x, y;
    };

    // an end of a tunnel, where the fruit comes and goes
    struct Tunnel
    {
        Point m_Tile;
        int m_nDirection;   // into the maze
    };

    // where a monster is at first, with the nest's shape
    struct GhostStart
    {
        Point m_Tile;       // 0x688
        Point m_Place;      // 0x698: in the characters' units
        int m_nDirection;   // 0x6a8
    };

    enum {
        WRAP_X = 1,     // CheckWrapAround's: beside the maze
        WRAP_Y = 2      // above or below it
    };

    CGameSettings *m_pSettings;                         // 0x00: the game loop's
    std::vector<Tunnel> m_Tunnels;                      // 0x08 to 0x68
    std::vector<Point> m_PowerPellets;                  // 0x98 and 0xc8: their cells in the map
    unsigned char m_Map[CGameSettings::MOST_MAP_SIZE];  // 0xf8: as the stage starts
    int m_nPellets;                                     // 0x558: how many there are at the start
    GhostStart m_GhostStarts[4];
    int m_nNestTop;                                     // 0x6ac: between these two they go up and down
    int m_nNestBottom;                                  // 0x6ae
    bool m_bPowerPelletsShown;                          // 0x6b6: they blink
    int m_nSiren;                                       // 0x6b8: the one that sounds, 0 to 4
    int m_nSirenStep;                                   // 0x6bc: after so many pellets comes the next
    int m_nNextSiren;                                   // 0x6c0: when so many are eaten

    explicit CMaze(CGameSettings *settings);
    void Init();
    void ClearVRAM();
    void DrawGameLevel();
    void InitPellets();
    void DrawPlayerPellets();
    void InitPlayersLevelData();
    void SuspendGameMaze(MazeSuspendGameData *data);
    bool ResumeGameMaze(const MazeSuspendGameData *data);
    void InitGameState();
    void SetDifficultySettings();
    void InitCharacterState();
    void Run(int ticks);
    void UpdateScore(int points);
    void PlaySiren();
    void StopSirens();
    void StartPower();
    void CatchGhost(int number);
    void SavePelletsConfiguration();
    void CheckGhostsExitHomeCounters();
    void UpdateDifficultyFlags();
    int CalcPath(Point from, int direction, Point to, bool checkNoTurns, unsigned char *waysTaken);
    int CalcRandomPath(Point from, int direction);
    bool IsNoTurn(Point tile, int direction);
    int FindWayIntoView(Point from, bool checkNoTurns);
    int FindWay(int from, int to, int &length, int notFirst = -1, bool pastPower = true);

    // the map's size, with two cells of room around the maze. (New: the game's is always 32x35.)
    static int GetMapColumns();
    static int GetMapRows();
    static int GetMapSize();
    static int GetWidth();      // in the characters' units
    static int GetHeight();
    static Point EditorTile2GameTile(int x, int y);
    static Point VRAM2TilePos(int index);
    static int TilePos2VRAM(int x, int y);
    static Point VRAM2ScreenCoordinates(int index);
    static Point Pos2TilePos(int x, int y);
    static Point GetPosition(const CStageData::Place &place);
    static Point WorldToScreenCoordinates(int x, int y);
    static int CheckWrapAround(int x, int y);
    static Point GetStep(int direction);
    static int Distance2(Point a, Point b);
    static bool IsPlaceOf(const std::vector<CStageData::Place> &places, Point tile);
    static int GetNeighbor(int index, int direction);
    bool IsThisTileAWall(int x, int y);
    bool IsWallBeside(int index, int direction);

    void DrawPellets(NamcoWorks::System::Rendering::Renderer *renderer);
    void DrawBonusFruits();
    void DrawPowerPellets(NamcoWorks::System::Rendering::Renderer *renderer);
    void DrawNestDoor(NamcoWorks::System::Rendering::Renderer *renderer, bool closed, bool blink);
    void DrawGhosts(bool panic);

private:
    void RunSingleStep();
    void CheckGhostHits();
    void UpdateSiren();
    void CheckGhostsExitHome();
    void CheckForOrientationChange(int time);
    void UpdatePowerPelletState(int ticks);
    void DrawPelletsOfKind(NamcoWorks::System::Rendering::Renderer *renderer, unsigned char tile, int kind, const char *frame);
};
