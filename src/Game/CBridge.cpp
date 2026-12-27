// CBridge, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CBridge.h"
#include "Game/Achievements.h"
#include "Game/CProgressData.h"
#include "Game/PacManTEWindow.h"
#include "Game/SoundLoader.h"
#include "Mods/Effects.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include <cmath>

using NamcoWorks::System::Configuration::DeviceProfile;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;

CBridge *CBridge::m_pInstance;
bool CBridge::m_bAllowMove = true;
const unsigned int CBridge::DIRECTION_KEYS[4] = {KEY_RIGHT, KEY_DOWN, KEY_LEFT, KEY_UP};

// 0x419578
CBridge::CBridge()
    : m_bDemo(false), m_bGame(false), m_nResumeTime(0), m_pGameLoop(nullptr), m_pCoffeebreakLoop(nullptr), m_nWidth(0), m_nHeight(0), m_nPlayWidth(0), m_nPlayHeight(0), m_nTileSize(0), m_nMazeY(0), m_nMazeX(0),
      m_pObjects(nullptr), m_pPellets(nullptr), m_pFruits(nullptr), m_uKeys(0), m_fTouchX(-1.0f), m_fTouchY(-1.0f), m_nContinues(CONTINUES), m_eGoToMenu(GO_TO_NONE), m_Settings()
{
    m_pInstance = this;
    m_pGameLoop = new CGameLoop(&m_Settings);
    m_pCoffeebreakLoop = new CCoffeebreakLoop();
}

// 0x4198e4
CBridge::~CBridge()
{
    delete m_pCoffeebreakLoop;
    delete m_pGameLoop;
    m_pInstance = nullptr;
}

// 0x2c3164
CBridge *CBridge::GetInstance()
{
    return m_pInstance;
}

// 0x2c981c: in the middle, but in a wide page with the joystick there is more room on its side
int CBridge::GetXOrg(int width, int height, int mazeWidth)
{
    int mode = PacManTEWindow::GetInstance()->GetControlMode();
    int spare = width - mazeWidth;
    if (height < width && mode == CONTROL_JOYSTICK)
        return spare * 5 / 8;
    if (height < width && CONTROL_JOYSTICK < mode)
        return spare * 3 / 8;
    return spare / 2;
}

// 0x36d458, with InitBridgeGraphics (0x36c760): the names of the sprites' files end in the size of a cell, as in "t21.mmg".
// The scores are above the maze, with the lives and fruits below it; what is left is for the controls, in a high page all
// at the bottom.
void CBridge::InitBridge(int width, int height)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    m_pObjects = window->GetPooledSprite(ResourcesPool::SPRITE_OBJECTS);
    m_pPellets = window->GetPooledSprite(ResourcesPool::SPRITE_PELLETS);
    m_pFruits = window->GetPooledSprite(ResourcesPool::SPRITE_FRUITS);
    String name = window->GetPooledResourceName(ResourcesPool::SPRITE_OBJECTS);
    m_nTileSize = String(name.c_str() + name.Length() - 6).ToInt();
    m_nWidth = width;
    m_nHeight = height;
    int mazeWidth = m_nTileSize * 28;
    int mazeHeight = m_nTileSize * 31;
    int fruitHeight = m_pFruits->GetFrameHeight(0);
    m_nMazeX = GetXOrg(width, height, mazeWidth);
    m_BottomControls = m_LeftControls = m_RightControls = nwRectT<int>(0, 0, 0, 0);
    if (height < width) {
        m_nPlayWidth = (mazeWidth / 10 + 2) * 10;
        m_nPlayHeight = height;
        int scoreHeight = m_pObjects->GetFrameHeight(m_pObjects->GetFrameByName("NUMBER_0"));
        int spare = (height - mazeHeight - scoreHeight - fruitHeight) / 4;
        m_nMazeY = scoreHeight + (0 < spare ? spare : 0) * 2;
        int mazeBottom = m_nMazeY + mazeHeight;
        m_BelowMaze = nwRectT<int>(m_nMazeX, mazeBottom, mazeWidth, height - mazeBottom);
        m_LeftControls = nwRectT<int>(0, 0, m_nMazeX - (m_nPlayWidth - mazeWidth) / 2, height);
        int right = m_LeftControls.right + m_nPlayWidth;
        m_RightControls = nwRectT<int>(right, 0, width - right, height);
    } else {
        bool tall = 1.45f <= (float)height / (float)width;
        m_nPlayWidth = width;
        m_nPlayHeight = mazeHeight;
        int scoreHeight = m_pObjects->GetFrameHeight(m_pObjects->GetFrameByName("HIGH_SCORE"));
        m_nMazeY = (int)((float)scoreHeight * (tall ? 1.5f : 1.3f));
        int belowHeight = (int)((float)fruitHeight * (tall ? 1.5f : 1.0f));
        m_BelowMaze = nwRectT<int>(m_nMazeX, m_nMazeY + mazeHeight, mazeWidth, belowHeight);
        if (height != width)
            m_BottomControls = nwRectT<int>(0, m_BelowMaze.bottom, width, height - m_BelowMaze.bottom);
    }
    m_AboveMaze = nwRectT<int>(m_nMazeX, 0, mazeWidth, m_nMazeY);
    if (m_pCoffeebreakLoop->IsPlaying())
        m_pCoffeebreakLoop->Init(m_pCoffeebreakLoop->GetScene());       // again, for the new size
}

// part of 0x2ecc38: the stage in the stage data, from its beginning
void CBridge::FromMenuStartGame()
{
    m_eGoToMenu = GO_TO_NONE;
    m_nContinues = CONTINUES;
    m_nResumeTime = 0;
    m_pCoffeebreakLoop->Stop();
    m_pGameLoop->Init();
    if (m_bDemo)
        m_Settings.m_nLives = 1;
    m_bGame = !m_bDemo;
    Achievements::m_pKernelModuleInst->OnGameStart();
}

// 0x2c9614: the game is over, or left for good
void CBridge::FromMenuAbandonGame()
{
    SoundLoader::GetInstance()->StopAllSounds();
    m_pCoffeebreakLoop->Stop();
    m_bGame = false;
    m_bDemo = false;
}

// 0x2ec53c, with MenuPausePage's part of it
void CBridge::FromMenuResumeGame()
{
    m_nResumeTime = 2000;
}

// part of 0x3d3118 (MenuContinueGamePage::DoActionAfterTokensSpent): with new lives, the stage and score as they were
void CBridge::ContinueGame()
{
    m_nContinues = m_nContinues - 1;
    PacManTEWindow::GetInstance()->SetSavedGameState(GAME_STATE_PLAYING);
    m_Settings.m_nState = CGameLoop::STATE_DEAD;
    m_Settings.m_nLives = CProgressData::GetInstance()->m_nLives;
    m_Settings.m_uPaint &= ~CGameLoop::PAINT_GAME_OVER;
    m_pGameLoop->ClearFruitTask();
}

// part of 0x2ec9d0 (CGameLoop::PauseGame), as handleMenuBack calls it. A scene is only ended by it.
void CBridge::PauseGame()
{
    if (m_eGoToMenu != GO_TO_NONE)
        return;
    if (m_bDemo) {
        SetGoToMenu(GO_TO_DEMO_END);
        return;
    }
    if (m_pCoffeebreakLoop->IsPlaying()) {
        m_pCoffeebreakLoop->Skip();
        return;
    }
    m_nResumeTime = 0;
    m_pGameLoop->PauseGame();
    SetGoToMenu(GO_TO_PAUSE);
    ClearDirectionKeys();
}

// 0x2cbd4c: after a pause the game waits a little first
void CBridge::OnUpdate(int ticks)
{
    if (m_pCoffeebreakLoop->IsPlaying()) {
        m_pCoffeebreakLoop->FrameProc(ticks);
        return;
    }
    m_pGameLoop->m_Layout.Update(ticks);
    if (0 < m_nResumeTime) {
        m_nResumeTime = m_nResumeTime - ticks;
        if (0 < m_nResumeTime)
            return;
        SoundLoader::GetInstance()->ResumePausedSounds();
        Scripts::OnPause(false);
        if (m_Settings.m_nState == CGameLoop::STATE_PLAYING)
            m_pGameLoop->PostEyesSound();
    }
    m_pGameLoop->FrameProc(ticks);
}

// 0x2c33d8
void CBridge::SetGoToMenu(int menu)
{
    m_eGoToMenu = menu;
}

// ---------------------------------------------------------------- the keys and swipes

// 0x2c38a4. (New: scripts can change what the keys mean.)
void CBridge::HandleNonTouch(unsigned int key)
{
    key = Scripts::OnDirection(Effects::GetKey(key));
    if (key != 0)
        m_uKeys = key;
}

// 0x2c3280: on the way she already goes
void CBridge::ClearDirectionKeys()
{
    m_uKeys = DIRECTION_KEYS[m_Settings.m_Puckman.m_nDirection];
}

// 0x2f7d2c, with NewNAIclassicTouchesChangedWithEvent (0x2f7668) and CGameLoop's EventHandler (0x2ecaf8), the pause
// button and the joystick, or a swipe: each touch can turn her once, as soon as it has gone far enough
void CBridge::HandleTouch(int phase, float x, float y)
{
    if (m_pCoffeebreakLoop->IsPlaying())
        return;
    if (m_pGameLoop->m_Layout.ButtonPressed(x, y, phase)) {
        PauseGame();
        return;
    }
    if (PacManTEWindow::GetInstance()->GetControlMode() != CONTROL_SWIPE)
        return;
    if (phase == TOUCH_BEGAN)
        m_bAllowMove = true;
    unsigned int key = 0;
    if (phase == TOUCH_BEGAN || m_fTouchX < 0.0f || m_fTouchY < 0.0f) {
        m_fTouchX = x;
        m_fTouchY = y;
    } else if (m_bAllowMove) {
        key = GetSwipeKey(x, y);
    }
    if (key != 0) {
        HandleNonTouch(key);
        m_bAllowMove = false;
    }
    if (phase == TOUCH_ENDED)
        m_fTouchX = m_fTouchY = -1.0f;
}

// part of 0x2f7668, with DeviceModel::GetSwipeDragMin (0x2f74f0): the way of a swipe, or 0 when it is still too short. One
// that is nearly diagonal means the other way when she comes to a road there, or is in a corner that only leaves that one.
unsigned int CBridge::GetSwipeKey(float x, float y)
{
    float dx = x - m_fTouchX;
    float dy = y - m_fTouchY;
    float horizontal = std::fabs(dx);
    float vertical = std::fabs(dy);
    float shortest = (float)(PacManTEWindow::GetInstance()->GetSwipeSensitivity() * DeviceProfile::GetDPI() / 160 - 5);
    int across = dx < 0.0f ? CStageData::DIRECTION_LEFT : CStageData::DIRECTION_RIGHT;
    int along = dy < 0.0f ? CStageData::DIRECTION_UP : CStageData::DIRECTION_DOWN;
    bool sideways = vertical < horizontal;
    int direction = sideways ? across : along;
    int other = sideways ? along : across;
    float longer = sideways ? horizontal : vertical;
    float shorter = sideways ? vertical : horizontal;
    if (longer <= shortest)
        return 0;
    if (longer < shorter * 1.5f &&
        ((m_Settings.m_Puckman.m_nDirection == direction && isPath(direction, other)) || isInCorner(direction, other ^ 2)))
        return DIRECTION_KEYS[other];
    return DIRECTION_KEYS[direction];
}

// 0x2c5f20: whether she can turn that way somewhere on the road she is on
bool CBridge::isPath(int direction, int turn)
{
    CMaze &maze = m_pGameLoop->m_Maze;
    int start = m_Settings.m_Puckman.m_nIndex;
    CMaze::Point tile = CMaze::VRAM2TilePos(start);
    if (CMaze::CheckWrapAround(tile.x, tile.y) != 0)
        return false;
    int index = start;
    do {
        if (!maze.IsWallBeside(index, turn))
            return true;
        if (maze.IsWallBeside(index, direction))
            return false;
        CMaze::Point last = CMaze::VRAM2TilePos(index);
        index = CMaze::GetNeighbor(index, direction);
        tile = CMaze::VRAM2TilePos(index);
        int tunnel = CMaze::CheckWrapAround(tile.x, tile.y);
        if (tunnel == CMaze::WRAP_X)
            index = CMaze::TilePos2VRAM(CMaze::GetMapColumns() - 1 - last.x, last.y);
        else if (tunnel == CMaze::WRAP_Y)
            index = CMaze::TilePos2VRAM(last.x, CMaze::GetMapRows() - 1 - last.y);
    } while (index != start);
    return false;
}

// 0x2c3464
bool CBridge::isInCorner(int direction, int other)
{
    CMaze &maze = m_pGameLoop->m_Maze;
    int index = m_Settings.m_Puckman.m_nIndex;
    return maze.IsWallBeside(index, direction) && maze.IsWallBeside(index, other);
}

// 0x2c31c0
void CBridge::OnPaint(NamcoWorks::System::Rendering::Renderer *renderer)
{
    if (m_pCoffeebreakLoop->IsPlaying())
        m_pCoffeebreakLoop->Paint(renderer);
    else
        m_pGameLoop->Paint(renderer);
}
