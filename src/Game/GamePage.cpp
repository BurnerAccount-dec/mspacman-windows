// GamePage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/GamePage.h"
#include "Game/Achievements.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/CStageData.h"
#include "Game/Maze.h"
#include "Game/MazeWidget.h"
#include "Game/LeaderboardSpecific.h"
#include "Game/MenuContinueGamePage.h"
#include "Game/MenuGameWonPage.h"
#include "Game/MenuMainPage.h"
#include "Game/MenuPausePage.h"
#include "Game/MenuResultPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/SoundLoader.h"
#include "Game/TitlePage.h"
#include "Mods/ModFolder.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "Platform/JavaBridge.h"

using NamcoWorks::Grin::Appearance;
using NamcoWorks::Grin::LayeredWidget;
using NamcoWorks::Grin::Layers::ImageLayer;
using NamcoWorks::System::Importers::ImageData;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;

ClassDesc *GamePage::CD;

// 0x4324f0 and 0x43235c, with InitGamePage (0x4320a8): a new game, of the kind and from the stage chosen before; one that was left
// unfinished, as CBridge::CheckStoredGame found it; or the demo, from the first stage. (The game also has the packs' mazes and
// the tournaments.)
GamePage::GamePage(int kind) : m_eGameType(0), m_pMazeWidget(nullptr), m_pBlinkMazeWidget(nullptr), m_pMaze(nullptr), m_nDemoTime(0)
{
    static const char *const progressFiles[] = {
        "generic/progress_info/progress_classic_easy.txt",
        "generic/progress_info/progress_classic_normal.txt",
        "generic/progress_info/progress_classic_original.txt",
    };
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    CBridge *bridge = CBridge::GetInstance();
    SetSuportsAds(false);
    bridge->m_bDemo = kind == KIND_DEMO;
    if (kind != KIND_DEMO) {
        window->m_SaveData.m_uFruitsEaten = 0;
        window->m_SaveData.m_uFruitCount = 0;
        window->m_SaveData.m_uGhostCount = 0;
        window->m_SaveData.m_uLivesLost = 0;
    }
    if (kind == KIND_NEW)
        window->SetSavedGameState(GAME_STATE_PLAYING);
    m_eGameType = kind == KIND_DEMO ? window->GetDifficultyMode() : window->m_SaveData.m_uLastGameType;
    if (m_eGameType < 3) {
        window->SetCurrentGameMode(GAME_MODE_CLASSIC);
        CProgressData::GetInstance()->LoadProgressFromFile(progressFiles[m_eGameType]);
    }
    if (kind == KIND_NEW && ModFolder::IsOpen()) {      // new: the player's own stages
        ModFolder::ReadForNewGame();
        if (!ModFolder::GetStages().empty())
            CProgressData::GetInstance()->ParseProcessDataFile(ModFolder::GetStages().c_str());
        int stages = CProgressData::GetInstance()->m_nStages;
        if (stages != -1 && stages <= PacManTEWindow::DecodeValue(window->GetCurrentLevel()))
            window->SetCurrentLevel(PacManTEWindow::EncodeValue((unsigned short)(stages - 1)));
    }
    LoadMaze(kind == KIND_DEMO ? 0 : PacManTEWindow::DecodeValue(window->GetCurrentLevel()));
    bridge->FromMenuStartGame();
    if (kind == KIND_NEW)
        ModFolder::RunScripts();
    if (kind == KIND_RESUME)
        bridge->RestoreGame();
}

// 0x430268
GamePage::~GamePage()
{
    delete m_pMaze;
}

// 0x4324ac
void *GamePage::InstantiateClass()
{
    return new GamePage();
}

// 0x2b3a58
ClassDesc *GamePage::GetCD()
{
    return CD;
}

// 0x364578
bool GamePage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354d2c
bool GamePage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x431688: unless it is the one it has. The page needs PrepareMazeWidget after it, for the new maze's picture.
bool GamePage::LoadMaze(int stage)
{
    String name = CProgressData::GetInstance()->GetMazeName(stage);
    if (name == m_sMazeName && !m_bMazeChanged)
        return false;
    m_bMazeChanged = false;
    m_sMazeName = name;
    delete m_pMaze;
    m_pMaze = new Maze();
    bool loaded = ModFolder::IsMaze(name.c_str()) ? ModFolder::LoadMaze(name.c_str(), *m_pMaze) : m_pMaze->Load(name);
    if (!loaded && ModFolder::IsInUse()) {      // new: the first maze in place of one with mistakes
        ModFolder::ReportError(std::string("The maze \"") + name.c_str() + "\" cannot be used; the game's first maze is there instead.");
        *m_pMaze = Maze();
        loaded = m_pMaze->Load(String(CProgressData::FIRST_MAZE));
    }
    if (loaded)
        CStageData::GetInstance()->ImportDataFromMaze(*m_pMaze);
    return true;
}

// 0x410d9c: made again for each window size, with the game going on
void GamePage::OnPageLoaded()
{
    CBridge::GetInstance()->InitBridge(m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
    PrepareMazeWidget();
    SetSleepMode(false);
    CustomMenuPage::OnPageLoaded();
    if (!CBridge::GetInstance()->m_bDemo)
        PacManTEWindow::GetInstance()->m_SaveData.m_bPlayedAnyMaze = true;
}

// 0x2ec014
void GamePage::OnPageUnloaded()
{
    SoundLoader *sounds = SoundLoader::GetInstance();
    sounds->PauseSounds();
    sounds->StopSound(SoundLoader::SOUND_START);
    sounds->StopSound(SoundLoader::SOUND_DIE);
    SetSleepMode(true);
    CustomMenuPage::OnPageUnloaded();
}

// 0x410b38. (The packs' mazes can have a picture behind them, too.)
void GamePage::PrepareMazeWidget()
{
    CBridge *bridge = CBridge::GetInstance();
    bridge->m_pGameLoop->m_Layout.m_nBelowFruit = 0;
    bridge->m_pGameLoop->m_Layout.m_BigFruit = nwRectT<int>(0, 0, 0, 0);
    DeleteAllChildren();
    m_pMaze->Decorate();
    if (bridge->m_nHeight < bridge->m_nWidth)
        SetGameplayLandscapeBackground();
    else
        SetGameplayPortraitBackground();
    m_pMazeWidget = MakeMazeWidget(MAZE_NORMAL);
    m_pBlinkMazeWidget = MakeMazeWidget(MAZE_BLINK);
    m_pBlinkMazeWidget->Show(false);
    bridge->m_pGameLoop->m_Layout.InitGameLayoutCommon();
}

void GamePage::ShowChangedMaze(bool colors)
{
    m_bMazeChanged = true;
    for (MazeWidget *widget : { m_pMazeWidget, m_pBlinkMazeWidget }) {
        if (widget == nullptr)
            continue;
        if (colors)
            widget->ReplaceColors();
        widget->DrawInEveryFrame();
    }
}

// part of PrepareMazeWidget in the game
MazeWidget *GamePage::MakeMazeWidget(int phase)
{
    CBridge *bridge = CBridge::GetInstance();
    MazeWidget *widget = new MazeWidget(m_pMaze, (MazeBlinkPhase)phase);
    widget->SetParent(this);
    widget->SetPosition(bridge->m_nMazeX, bridge->m_nMazeY);
    widget->Precache();
    return widget;
}

// 0x2c3210: the game is drawn over the maze's picture
void GamePage::OnPostPaint(Renderer *renderer, Appearance *appearance)
{
    CustomMenuPage::OnPostPaint(renderer, appearance);
    CBridge::GetInstance()->OnPaint(renderer);
}

// 0x3f2f80: back pauses. When the game is over it can be gone on with a few times.
void GamePage::DoAction(unsigned int action)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    PacManTEAPP *game = window->GetGameInstance();
    if (action == ACTION_GAME_WON)
        window->SetSavedGameState(GAME_STATE_WON);
    else if (action == ACTION_GAME_OVER)
        window->SetSavedGameState(GAME_STATE_CONTINUE);
    if (action == ACTION_BACK)
        CBridge::GetInstance()->PauseGame();
    else if (action == ACTION_PAUSE)
        game->SetPage(new MenuPausePage(), false);
    else if (action == ACTION_GAME_OVER && 0 < CBridge::GetInstance()->m_nContinues)
        game->SetPage(new MenuContinueGamePage(), false);
    else if (action == ACTION_GAME_OVER)
        DoGameResultsImmediateTransition();
    else if (action == ACTION_GAME_WON)
        game->SetPage(new MenuGameWonPage(), false);
}

// 0x3f2dc0: the score goes into the list of its difficulty, and the results are shown
void GamePage::DoGameResultsImmediateTransition()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    LeaderboardSpecific *scores = LeaderboardSpecific::m_pKernelModuleInst;
    int score = CBridge::GetInstance()->m_Settings.m_nScore;
    int board = window->m_SaveData.m_uLastGameType;
    bool best = false;
    if (board < LeaderboardSpecific::BOARDS) {
        if (0 < score)
            scores->RegisterScore(board, (unsigned int)score);
        best = (int)scores->GetHighScore(board) == score;
    }
    window->SetSavedGameState(GAME_STATE_NONE);
    Scripts::OnGameOver(score);
    CBridge::GetInstance()->FromMenuAbandonGame();
    Achievements::m_pKernelModuleInst->OnGameEnd(score);
    window->GetGameInstance()->SetPage(new MenuResultPage(score, best), false);
}

// part of 0x432f74 (TitlePage::DoAction): the pages as they were, with the game on hold behind the one on screen. (New: not with
// mods, which can be different ones now.)
bool GamePage::GoOnWithStoredGame()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    PacManTEAPP *game = window->GetGameInstance();
    int state = window->GetSavedGameState();
    if (state == GAME_STATE_NONE || GAME_STATE_WON < state || ModFolder::IsOpen() || !CBridge::GetInstance()->CheckStoredGame())
        return false;
    game->ClearPageHistory();
    CustomMenuPage *pages[] = {new MenuMainPage(), new GamePage(KIND_RESUME)};
    for (CustomMenuPage *page : pages) {
        page->SetGameInstance(game);
        game->AddPageToHistory(page);
    }
    if (state == GAME_STATE_PLAYING)
        game->SetPage(new MenuPausePage(), false);
    else if (state == GAME_STATE_CONTINUE)
        game->SetPage(new MenuContinueGamePage(), false);
    else
        game->SetPage(new MenuGameWonPage(), false);
    return true;
}

// 0x3d2e84: to the page that was left alone
void GamePage::ReturnFromDemo()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    CBridge::GetInstance()->FromMenuAbandonGame();
    window->GetGameInstance()->NavigateBackToPage(window->m_b6c2 ? TitlePage::CD : MenuMainPage::CD, false);
}

// 0x3f3174: a frame that took too long does not count. The maze's picture in its other colours is shown when it blinks. The
// demo ends after a while, or before anything of the game's end would come. (The game also pauses when the device is turned.)
int GamePage::OnUpdate(long long ticks)
{
    CBridge *bridge = CBridge::GetInstance();
    if (ticks <= 100)
        bridge->OnUpdate((int)ticks);
    if (bridge->m_bDemo) {
        enum { DEMO_TIME = 15000, PELLETS_LEFT = 4 };
        const CGameSettings &settings = bridge->m_Settings;
        m_nDemoTime = m_nDemoTime + (int)ticks;
        bool cleared = settings.m_nState == CGameLoop::STATE_PLAYING && settings.m_nPellets - settings.m_nPelletsEaten <= PELLETS_LEFT;
        if (DEMO_TIME < m_nDemoTime || cleared || settings.m_nState == CGameLoop::STATE_DEAD)
            bridge->SetGoToMenu(CBridge::GO_TO_DEMO_END);
    }
    bool blink = (bridge->m_Settings.m_uPaint & CGameLoop::PAINT_BLINK_MAZE) != 0;
    m_pMazeWidget->Show(!blink);
    m_pBlinkMazeWidget->Show(blink);
    int menu = bridge->m_eGoToMenu;
    bridge->SetGoToMenu(CBridge::GO_TO_NONE);
    CustomMenuPage::OnUpdate(ticks);
    if (menu == CBridge::GO_TO_DEMO_END)
        ReturnFromDemo();
    else if (menu == CBridge::GO_TO_PAUSE)
        DoAction(ACTION_PAUSE);
    else if (menu == CBridge::GO_TO_GAME_WON)
        DoAction(ACTION_GAME_WON);
    else if (menu != CBridge::GO_TO_NONE)
        DoAction(ACTION_GAME_OVER);
    return 0;
}

// 0x2f7e24. The demo ends with any touch. A double tap counts as letting go, so of two swipes from the same place within 0.3 seconds the second is lost, as
// in the game.
bool GamePage::OnTouch(TouchOutputEvent *event)
{
    if (CBridge::GetInstance()->m_bDemo) {
        CBridge::GetInstance()->SetGoToMenu(CBridge::GO_TO_DEMO_END);
        return true;
    }
    if (PacManTEWindow::m_bIsInputControllerConnected)
        return false;
    if (event->m_eType != -1 && event->m_eType < 10) {
        if (Scripts::OnTouch(event->m_iX, event->m_iY, event->m_eType == 0 ? "down" : event->m_eType == 2 ? "move" : "up"))
            return true;
        int phase = event->m_eType == 0 ? CBridge::TOUCH_BEGAN : event->m_eType == 2 ? CBridge::TOUCH_MOVED : CBridge::TOUCH_ENDED;
        CBridge::GetInstance()->HandleTouch(phase, event->m_iX, event->m_iY);
    }
    CustomMenuPage::OnTouch(event);
    return true;
}

// 0x2c9cbc: back when it is let go, the arrows when they are pressed
bool GamePage::OnKeyInput(int key, int, bool pressed)
{
    CBridge *bridge = CBridge::GetInstance();
    if (bridge->m_bDemo) {
        bridge->SetGoToMenu(CBridge::GO_TO_DEMO_END);
        return true;
    }
    if (PacManTEWindow::m_bIsInputControllerConnected)
        PacManTEWindow::m_bHideGraphicsForTouchControllers = true;
    if (key == 0x408 && !pressed && !PacManTEWindow::m_bIgnoreInputActionBack) {
        if (!m_bBackPressed) {
            m_bBackPressed = true;
            DoAction(ACTION_BACK);
            PacManTEWindow::GetInstance()->SetWasTouchLastInput(true);
        }
        return true;
    }
    PacManTEWindow::GetInstance()->SetWasTouchLastInput(false);
    if (!pressed)
        return true;
    switch (key) {
    case 0x426: bridge->HandleNonTouch(CBridge::KEY_UP); break;
    case 0x428: bridge->HandleNonTouch(CBridge::KEY_DOWN); break;
    case 0x425: bridge->HandleNonTouch(CBridge::KEY_LEFT); break;
    case 0x427: bridge->HandleNonTouch(CBridge::KEY_RIGHT); break;
    }
    return true;
}

// ---------------------------------------------------------------- around the maze

// parts of the two functions below in the game: what is behind the maze and the scores
void GamePage::AddBlackBackground(int left, int right, int bottom)
{
    LayeredWidget *black = new LayeredWidget("LayeredWidget");
    black->SetParent(m_pBackground);
    black->SetPosition(left, 0);
    black->SetSize(right - left, bottom);
    black->SetBkgColor(Color(Color::BLACK));
    black->m_bPaintBackground = true;
}

// 0x3f982c: the controls below the maze have a neon border as wide as the maze, open at the page's bottom. A square page
// has none, and is all black. (In the game its background picture shows in a thin line at each side of the maze.)
void GamePage::SetGameplayPortraitBackground()
{
    static const char INSIDE[] = "BORDER_INSIDE_CENTER_CENTER_LAYER";
    CBridge *bridge = CBridge::GetInstance();
    nwRectT<int> zone(bridge->m_BottomControls);
    SetBackgroundType(BACKGROUND_GAMEPLAY);
    bool controls = zone.top < zone.bottom;
    AddBlackBackground(0, bridge->m_nWidth, controls ? zone.top : bridge->m_nHeight);
    bridge->m_LeftInside = bridge->m_RightInside = nwRectT<int>(0, 0, 0, 0);
    if (!controls) {
        bridge->m_BottomInside = nwRectT<int>(0, bridge->m_BelowMaze.bottom, bridge->m_nWidth, bridge->m_nHeight - bridge->m_BelowMaze.bottom);
        return;
    }
    MomongaSprite *grid = PacManTEWindow::GetInstance()->GetPooledSprite(ResourcesPool::SPRITE_BORDERS_INVERTED);
    int corner = grid->GetModuleByName("BORDER_TOP_LEFT");
    int line = grid->GetModuleByName("BORDER_START_END");       // where the coloured line is in the corner
    int edge = grid->m_pModuleX[line] - grid->m_pModuleX[corner];
    int inside = grid->m_pModuleX[corner] + grid->m_pModuleWidth[corner] - (grid->m_pModuleX[line] + grid->m_pModuleWidth[line]);
    ImageLayer *topLeft = AddImageLayerToBackground(grid, "BORDER_TOP_LEFT");
    topLeft->SetPos(bridge->m_nMazeX - edge, zone.top);
    ImageLayer *topRight = AddImageLayerToBackground(grid, "BORDER_TOP_RIGHT");
    topRight->SetPos(bridge->m_nMazeX + bridge->m_nTileSize * 28 - topRight->GetWidth() + edge, zone.top);
    int cornerBottom = zone.top + topLeft->GetHeight();
    ImageLayer *left = AddImageLayerToBackground(grid, "BORDER_CENTER_LEFT");
    left->SetPos(topLeft->GetPosX(), cornerBottom);
    left->SetSize(left->GetWidth(), zone.bottom - cornerBottom);
    ImageLayer *right = AddImageLayerToBackground(grid, "BORDER_CENTER_RIGHT");
    right->SetPos(topRight->GetPosX(), cornerBottom);
    right->SetSize(right->GetWidth(), zone.bottom - cornerBottom);
    ImageLayer *top = AddImageLayerToBackground(grid, "BORDER_TOP_CENTER_LEFT");
    int topX = topLeft->GetPosX() + topLeft->GetWidth();
    top->SetPos(topX, zone.top);
    top->SetSize(topRight->GetPosX() - topX, top->GetHeight());
    bridge->m_BottomInside = nwRectT<int>(topX - inside, cornerBottom - inside, top->GetWidth() + inside * 2, inside + zone.bottom - cornerBottom);
    int outerRight = topRight->GetPosX() + topRight->GetWidth();
    if (0 < topLeft->GetPosX())
        FillInside(grid, "INSIDE_ONLY", INSIDE, 0, zone.top, topLeft->GetPosX(), zone.bottom);
    if (outerRight < zone.right)
        FillInside(grid, "INSIDE_ONLY", INSIDE, outerRight, zone.top, zone.right, zone.bottom);
}

// 0x3f8a40: the controls at both sides of the maze have a neon border as high as the maze, open at the page's sides
void GamePage::SetGameplayLandscapeBackground()
{
    static const char INSIDE[] = "BORDER_INSIDE_CENTER_CENTER_LAYER";
    CBridge *bridge = CBridge::GetInstance();
    bridge->m_BottomInside = nwRectT<int>(0, 0, 0, 0);
    SetBackgroundType(BACKGROUND_GAMEPLAY);
    AddBlackBackground(bridge->m_LeftControls.right, bridge->m_RightControls.left, bridge->m_nHeight);
    MomongaSprite *grid = PacManTEWindow::GetInstance()->GetPooledSprite(ResourcesPool::SPRITE_BORDERS_INVERTED);
    int corner = grid->GetModuleByName("BORDER_TOP_LEFT");
    int line = grid->GetModuleByName("BORDER_START_END");       // where the coloured line is in the corner
    int edge = grid->m_pModuleY[line] - grid->m_pModuleY[corner];
    int inside = grid->m_pModuleY[corner] + grid->m_pModuleHeight[corner] - (grid->m_pModuleY[line] + grid->m_pModuleHeight[line]);
    int borderTop = bridge->m_nMazeY - edge;
    int borderBottom = bridge->m_nMazeY + bridge->m_nTileSize * 31 + edge;
    for (int side = 0; side < 2; side++) {
        bool first = side == 0;     // the left one, with its border at its right
        nwRectT<int> zone(first ? bridge->m_LeftControls : bridge->m_RightControls);
        ImageLayer *top = AddImageLayerToBackground(grid, first ? "BORDER_TOP_RIGHT" : "BORDER_TOP_LEFT");
        int cornerX = first ? zone.right - top->GetWidth() : zone.left;
        top->SetPos(cornerX, borderTop);
        ImageLayer *bottom = AddImageLayerToBackground(grid, first ? "BORDER_BOTTOM_RIGHT" : "BORDER_BOTTOM_LEFT");
        bottom->SetPos(cornerX, borderBottom - bottom->GetHeight());
        ImageLayer *middle = AddImageLayerToBackground(grid, first ? "BORDER_CENTER_RIGHT" : "BORDER_CENTER_LEFT");
        middle->SetPos(cornerX, borderTop + top->GetHeight());
        middle->SetSize(middle->GetWidth(), bottom->GetPosY() - middle->GetPosY());
        int insideLeft = first ? 0 : cornerX + top->GetWidth() - inside;
        int insideRight = first ? cornerX + inside : bridge->m_nWidth;
        (first ? bridge->m_LeftInside : bridge->m_RightInside) =
            nwRectT<int>(insideLeft, middle->GetPosY() - inside, insideRight - insideLeft, middle->GetHeight() + inside * 2);
        int lineLeft = first ? 0 : cornerX + top->GetWidth();
        int lineRight = first ? cornerX : bridge->m_nWidth;
        ImageLayer *topLine = AddImageLayerToBackground(grid, "BORDER_TOP_CENTER_LEFT");
        topLine->SetPos(lineLeft, borderTop);
        topLine->SetSize(lineRight - lineLeft, topLine->GetHeight());
        ImageLayer *bottomLine = AddImageLayerToBackground(grid, "BORDER_BOTTOM_CENTER_LEFT");
        bottomLine->SetPos(lineLeft, borderBottom - bottomLine->GetHeight());
        bottomLine->SetSize(lineRight - lineLeft, bottomLine->GetHeight());
        if (0 < borderTop)
            FillInside(grid, "INSIDE_ONLY", INSIDE, zone.left, 0, zone.right, borderTop);
        if (borderBottom < zone.bottom)
            FillInside(grid, "INSIDE_ONLY", INSIDE, zone.left, borderBottom, zone.right, zone.bottom);
    }
    if (PacManTEWindow::GetInstance()->GetControlMode() == CONTROL_SWIPE)
        AddBigFruit();
}

// 0x398320 (CGameLayoutCommon::ComputeFruitZone): on the side with more room, the right one when both have the same. Only with
// swipes: the joystick would be there.
void GamePage::AddBigFruit()
{
    CBridge *bridge = CBridge::GetInstance();
    int leftWidth = bridge->m_LeftInside.right - bridge->m_LeftInside.left;
    int rightWidth = bridge->m_RightInside.right - bridge->m_RightInside.left;
    bool left = rightWidth < leftWidth;
    const nwRectT<int> &zone = left ? bridge->m_LeftInside : bridge->m_RightInside;
    int width = left ? leftWidth : rightWidth;
    int size = (int)((float)width * 0.8f);
    if (size <= 0)
        return;
    ImageData *image = PacManTEWindow::GetInstance()->GetPooledImageCustomSized(left ? ResourcesPool::IMAGE_START_LOGO : ResourcesPool::IMAGE_MENU_LOGO,
                                                                               size, size);
    ImageLayer *layer = m_pBackground->AddImageLayer("INGAME_BIG_FRUIT_LAYER", 0);
    layer->SetImageName(image->m_sSource.c_str());
    layer->SetPaintMode(1);
    layer->SetTextureCoordinates(0, 0, image->m_iWidth.m_iValue, image->m_iHeight.m_iValue);
    layer->SetColor(Color(Color::WHITE));
    layer->SetPos(zone.left + (width - size) / 2, zone.top);
    layer->SetSize(size, size);
    bridge->m_pGameLoop->m_Layout.m_nBelowFruit = zone.top + size;
    bridge->m_pGameLoop->m_Layout.m_BigFruit = nwRectT<int>(zone.left, zone.top, width, size);
}
