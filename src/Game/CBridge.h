// CBridge (libfmk.so, arm64): between the pages and the game: where the parts of the game's page are, the sprites it draws
// with, the keys and swipes, and the game loop.
#pragma once
#include "Game/CCoffeebreakLoop.h"
#include "Game/CGameLoop.h"
#include "Game/CGameSettings.h"
#include "NamcoWorksApi/Types/Rect.h"

namespace NamcoWorks { namespace System { namespace Importers { namespace Momonga { class MomongaSprite; } } } }

class CBridge
{
public:
    // the way Ms. Pac-Man is told to go, by arrow keys or swipes
    enum { KEY_UP = 1, KEY_DOWN = 2, KEY_LEFT = 4, KEY_RIGHT = 8 };
    static const unsigned int DIRECTION_KEYS[4];    // by CStageData's DIRECTION_

    enum { TOUCH_BEGAN = 0, TOUCH_MOVED = 1, TOUCH_ENDED = 3 };
    enum { GO_TO_NONE = 0, GO_TO_GAME_RESULTS = 1, GO_TO_DEMO_END = 2, GO_TO_CONTINUE = 3, GO_TO_PAUSE = 4, GO_TO_GAME_WON = 6 };

    enum { CONTINUES = 3 };

    bool m_bDemo;               // 0x31: the game plays by itself, for show
    bool m_bGame;               // there is a game that can be saved

    int m_nResumeTime;          // 0x08: until a game that was paused goes on
    CGameLoop *m_pGameLoop;     // 0x10
    CCoffeebreakLoop *m_pCoffeebreakLoop;   // 0x18: in place of the game while it plays
    int m_nWidth;               // 0x38: the page's
    int m_nHeight;              // 0x3a
    int m_nPlayWidth;           // 0x3c: the part with the maze; in a wide page the controls are at its sides
    int m_nPlayHeight;          // 0x3e
    int m_nTileSize;            // 0x40: a cell's, of the pictures picked for the window
    int m_nMazeY;               // 0x42
    int m_nMazeX;               // 0x44
    NamcoWorksApi::Types::nwRectT<int> m_AboveMaze;         // 0x4c: the scores
    NamcoWorksApi::Types::nwRectT<int> m_BelowMaze;         // 0x5c: the lives and fruits
    NamcoWorksApi::Types::nwRectT<int> m_BottomControls;    // 0x7c: with their border; empty in a wide page
    NamcoWorksApi::Types::nwRectT<int> m_LeftControls;      // 0x8c: empty in a high one
    NamcoWorksApi::Types::nwRectT<int> m_RightControls;     // 0x9c
    NamcoWorksApi::Types::nwRectT<int> m_LeftInside;        // 0x16a: the same three inside their borders
    NamcoWorksApi::Types::nwRectT<int> m_RightInside;       // 0x172
    NamcoWorksApi::Types::nwRectT<int> m_BottomInside;      // 0x17a
    NamcoWorks::System::Importers::Momonga::MomongaSprite *m_pObjects;  // 0xb0
    NamcoWorks::System::Importers::Momonga::MomongaSprite *m_pPellets;  // 0xb8
    NamcoWorks::System::Importers::Momonga::MomongaSprite *m_pFruits;   // 0xc0
    unsigned int m_uKeys;       // 0x120: a KEY_, which stays until the next one
    float m_fTouchX;            // 0x144: where a swipe starts; -1 for none
    float m_fTouchY;            // 0x148
    int m_nContinues;           // 0x11b: how often this game can still go on after the last life
    int m_eGoToMenu;            // 0x150: what the page has to do, a GO_TO_
    CGameSettings m_Settings;   // 0x158
    static bool m_bAllowMove;   // PacManTEWindow's in the game: a touch has not turned her yet

    static CBridge *m_pInstance;

    CBridge();
    ~CBridge();
    static CBridge *GetInstance();
    void InitBridge(int width, int height);
    void FromMenuStartGame();
    void FromMenuResumeGame();
    void FromMenuAbandonGame();
    void StoreGame();
    bool CheckStoredGame();
    void RestoreGame();
    void ContinueGame();
    void PauseGame();
    void OnUpdate(int ticks);
    void HandleTouch(int phase, float x, float y);
    void HandleNonTouch(unsigned int key);
    void ClearDirectionKeys();
    void SetGoToMenu(int menu);
    void OnPaint(NamcoWorks::System::Rendering::Renderer *renderer);

private:
    unsigned int GetSwipeKey(float x, float y);
    bool isPath(int direction, int turn);
    bool isInCorner(int direction, int other);
    static int GetXOrg(int width, int height, int mazeWidth);
};
