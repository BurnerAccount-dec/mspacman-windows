// starttest: the game started as the window starts it (appInit), on the stand-in OpenGL driver, and run frame by frame:
// the files the resource pool picks for each window size, the logo page's 4 seconds, everything loaded by the loading
// thread, the fonts' sizes, the title page's layout and blinking text, new window sizes, the main menu's layout, keys,
// touches and scrolling, the options and saving them, the pages before a game, the mazes, playing, the monsters, the fruits,
// the sounds (which are not heard), the controls, pausing, the help page's text, the terms, the achievements, the
// demo, going on with a game that was left, the question before leaving, and shutting down. The picks and the font sizes are the ones the game's own code gives. It is apart from apktest because the game has to start in a program
// where nothing ran before.
#include "GLRecorder.h"
#include "Game/Achievements.h"
#include "Game/AchievementsWidget.h"
#include "Game/App.h"
#include "Game/AttractPresentationPage.h"
#include "Game/CBridge.h"
#include "Game/CGhostAI.h"
#include "Game/CProgressData.h"
#include "Game/CStageData.h"
#include "Game/CustomMenuButton.h"
#include "Game/CustomScrollableText.h"
#include "Game/EULAPopupPage.h"
#include "Game/GamePage.h"
#include "Game/InitialLoadingPage.h"
#include "Game/LeaderboardSpecific.h"
#include "Game/LogoPage.h"
#include "Game/Maze.h"
#include "Game/MazeWidget.h"
#include "Game/MenuContinueGamePage.h"
#include "Game/MenuGameWonPage.h"
#include "Game/MenuHelpPage.h"
#include "Game/MenuMainPage.h"
#include "Game/MenuMyProfileAchievementsPage.h"
#include "Game/MenuMyProfileHighscorePage.h"
#include "Game/MenuMyProfilePage.h"
#include "Game/MenuOptionsPage.h"
#include "Game/MenuPausePage.h"
#include "Game/MenuQuitAppConfirmPage.h"
#include "Game/MenuQuitGameConfirmPage.h"
#include "Game/MenuResultPage.h"
#include "Game/MenuStartPage.h"
#include "Game/MenuTutorialPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/SaveGame.h"
#include "Game/SoundLoader.h"
#include "Game/SuspendGameData.h"
#include "Game/TitlePage.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/InputEvents.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/Layer.h"
#include "NamcoWorks/Grin/Standard/Button.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorksApi/Streams/ApkManager.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "Platform/GLES11.h"
#include <cstdio>
#include <cstring>

using NamcoWorks::System::Kernel::Root;
using NamcoWorksApi::Types::String;

// a frame of 16 ms, whatever the clock says
static void Frame()
{
    Root::ResumeOneFrame();
    Root::Tick();
}

static bool Shows(NamcoWorks::System::Reflection::ClassDesc *kind)
{
    PacManTEAPP *game = PacManTEWindow::GetInstance()->GetGameInstance();
    return !game->IsLoadingPageVisible() && game->m_pCurrentPage->IsKindOf(kind) && game->m_pCurrentPage->IsVisible();
}

// a hash of the file picked for every resource
static unsigned int Picks(ResourcesPool *pool, int width, int height)
{
    pool->SetSpecificResources(width, height);
    unsigned int hash = 0x811c9dc5u;
    for (int i = 0; i < pool->m_Resources.m_nCount; i++) {
        int picked = pool->m_Resources[i] != nullptr ? pool->m_Resources[i]->m_nSelected : -2;
        hash = (hash ^ (unsigned int)(picked + 2)) * 0x01000193u;
    }
    return hash;
}

static int failures = 0;

static void check(bool ok, const char *what)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        failures++;
}

// the title page's logo and text are inside its border, the text under the logo unless the page is wide
static bool TitleFits(TitlePage *page)
{
    using NamcoWorks::Grin::Layers::Layer;
    Layer *left = page->m_pBackground->GetLayer("BORDER_CENTER_LEFT", 0);
    Layer *right = page->m_pBackground->GetLayer("BORDER_CENTER_RIGHT", 0);
    Layer *top = page->m_pBackground->GetLayer("BORDER_TOP_CENTER_LEFT", 0);
    Layer *bottom = page->m_pBackground->GetLayer("BORDER_BOTTOM_CENTER_LEFT", 0);
    Layer *logo = page->m_pBackground->GetLayer("reg_wall", 0);
    const NamcoWorksApi::Types::nwRectT<int> &text = page->m_pContinue->m_Layout;
    int logoBottom = logo->GetPosY() + logo->GetHeight();
    printf("      title page %dx%d: logo %d,%d %dx%d, text at %d to %d\n", page->m_Layout.right, page->m_Layout.bottom,
           logo->GetPosX(), logo->GetPosY(), logo->GetWidth(), logo->GetHeight(), text.top, text.bottom);
    bool wide = page->m_Layout.bottom < page->m_Layout.right;
    return left->GetPosX() + left->GetWidth() <= logo->GetPosX() && logo->GetPosX() + logo->GetWidth() <= right->GetPosX() &&
           top->GetPosY() + top->GetHeight() <= logo->GetPosY() && logoBottom <= bottom->GetPosY() &&
           text.bottom <= bottom->GetPosY() && (wide || logoBottom <= text.top);
}

// the options' buttons are one below the other, each option clear of its button's text and of the sign, inside the button
static bool OptionsFit(MenuOptionsPage *page)
{
    bool fits = page->m_nButtons == 4;
    int above = 0;
    printf("      options %dx%d:", page->m_Layout.right, page->m_Layout.bottom);
    for (int i = 0; i < 4; i++) {
        CustomMenuButton *button = (CustomMenuButton *)page->m_Buttons[i];
        printf(" %d,%d %dx%d", button->m_Layout.left, button->m_Layout.top, button->m_Layout.right - button->m_Layout.left,
               button->m_Layout.bottom - button->m_Layout.top);
        fits = fits && button->IsVisible() && above <= button->m_Layout.top;
        above = button->m_Layout.bottom;
        if (!button->IsOptionsButton())
            continue;
        int textRight = button->m_pText->m_Layout.left + button->m_pText->m_Bounds.right;
        int textBottom = button->m_pText->m_Layout.top + button->m_pText->m_Bounds.bottom;
        int optionLeft = button->m_pOptionText->m_Layout.left + button->m_pOptionText->m_Bounds.left;
        int optionTop = button->m_pOptionText->m_Layout.top + button->m_pOptionText->m_Bounds.top;
        printf(button->m_bTwoRows ? " (two rows)" : " (one row)");
        fits = fits && (button->m_bTwoRows ? textBottom <= optionTop : textRight < optionLeft) &&
               button->m_pOptionText->m_Layout.right < button->m_pToggle->m_Layout.left &&
               button->m_pToggle->m_Layout.right < button->m_Layout.right - button->m_Layout.left &&
               button->m_pOptionText->m_Layout.bottom <= button->m_Layout.bottom - button->m_Layout.top;
    }
    printf("\n");
    return fits;
}

// the stage's name, the arrows and the number between them are side by side in their button
static bool LevelFits(MenuStartPage *page)
{
    CustomMenuButton *button = page->m_pLevel;
    int textRight = button->m_pText->m_Layout.left + button->m_pText->m_Bounds.right;
    int leftMiddle = (button->m_pLeftArrow->m_Layout.left + button->m_pLeftArrow->m_Layout.right) / 2;
    int rightMiddle = (button->m_pRightArrow->m_Layout.left + button->m_pRightArrow->m_Layout.right) / 2;
    int numberLeft = button->m_pOptionText->m_Layout.left + button->m_pOptionText->m_Bounds.left;
    int numberRight = button->m_pOptionText->m_Layout.left + button->m_pOptionText->m_Bounds.right;
    printf("      start page %dx%d: \"stage\" to %d, arrows at %d and %d, the number %d to %d\n", page->m_Layout.right,
           page->m_Layout.bottom, textRight, leftMiddle, rightMiddle, numberLeft, numberRight);
    return page->m_nButtons == 4 && textRight < leftMiddle && leftMiddle < numberLeft && numberRight < rightMiddle &&
           rightMiddle < button->m_Layout.right - button->m_Layout.left;
}

// the maze's picture is where the map says its cells are, in the page, with the controls' places beside or below it
static bool GameFits(GamePage *page)
{
    CBridge *bridge = CBridge::GetInstance();
    const NamcoWorksApi::Types::nwRectT<int> &maze = page->m_pMazeWidget->m_Layout;
    int width = page->m_Layout.right;
    int height = page->m_Layout.bottom;
    CMaze::Point tile = CMaze::EditorTile2GameTile(0, 0);
    CMaze::Point first = CMaze::VRAM2ScreenCoordinates(CMaze::TilePos2VRAM(tile.x, tile.y));
    tile = CMaze::EditorTile2GameTile(27, 30);
    CMaze::Point last = CMaze::VRAM2ScreenCoordinates(CMaze::TilePos2VRAM(tile.x, tile.y));
    printf("      game page %dx%d: cells of %d, the maze %d,%d to %d,%d\n", width, height, bridge->m_nTileSize, maze.left, maze.top,
           maze.right, maze.bottom);
    int size = bridge->m_nTileSize;
    bool places = width < height ? maze.bottom < bridge->m_BottomControls.top && bridge->m_BottomControls.bottom == height
                                 : bridge->m_LeftControls.right < maze.left && maze.right < bridge->m_RightControls.left;
    return page->m_pMaze->m_Tileset.m_nTileSize == size && maze.right - maze.left == size * 28 && maze.bottom - maze.top == size * 31 &&
           0 <= maze.left && maze.right <= width && 0 < maze.top && maze.bottom < height && (places || width == height) &&
           first.x == maze.left + (size + 1) / 2 && first.y == maze.top + (size + 1) / 2 &&
           last.x == first.x + size * 27 && last.y == first.y + size * 30 && page->m_pMazeWidget->m_pPrerendered != nullptr &&
           page->m_pMazeWidget->IsVisible() && !page->m_pBlinkMazeWidget->IsVisible();
}

// every road of the maze that is in reach of Ms. Pac-Man's start, by the tunnels too, counting the pellets on the way
static int ReachablePellets(CMaze &maze)
{
    std::vector<bool> seen((size_t)CGameSettings::MAP_SIZE);
    const CStageData::Place &pacman = CStageData::GetInstance()->m_Pacman;
    std::vector<CMaze::Point> open(1, CMaze::EditorTile2GameTile(pacman.x, pacman.y));
    int pellets = 0;
    while (!open.empty()) {
        CMaze::Point tile = open.back();
        open.pop_back();
        size_t index = (size_t)CMaze::TilePos2VRAM(tile.x, tile.y);
        tile = CMaze::VRAM2TilePos((int)index);
        if (seen[index] || maze.IsThisTileAWall(tile.x, tile.y))
            continue;
        seen[index] = true;
        if (CProgressData::IsPellet(maze.m_pSettings->m_PlayerPellets[index]))
            pellets++;
        static const int steps[][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (const auto &step : steps)
            open.push_back({ tile.x + step[0], tile.y + step[1] });
    }
    return pellets;
}

// the main menu, noting what its buttons ask for
class MenuProbe : public MenuMainPage
{
public:
    unsigned int m_uAsked = 0;
    void DoAction(unsigned int action) override { m_uAsked = action; }
};

enum { KEY_UP = 0x426, KEY_DOWN = 0x428, KEY_SELECT = 0x40d, KEY_BACK = 0x408 };

// a key pressed and let go
static void Key(int key)
{
    SendKeyFromVirtualKeyboard(key, 0, true);
    SendKeyFromVirtualKeyboard(key, 0, false);
    for (int i = 0; i < 20; i++)
        Frame();
}

// a touch on a button, left and right of its middle in turn: twice in one place would be a double tap
static void Touch(NamcoWorks::Grin::Widget *button)
{
    int x = 0, y = 0;
    button->GetAbsolutePosition(x, y);
    static int side = 1;
    side = 4 - side;
    float middleX = (float)(x + (button->m_Layout.right - button->m_Layout.left) * side / 4);
    float middleY = (float)(y + (button->m_Layout.bottom - button->m_Layout.top) / 2);
    appTouch(middleX, middleY, 0, 0);
    Frame();
    appTouch(middleX, middleY, 0, 1);
    for (int i = 0; i < 20; i++)
        Frame();
}

static bool alone = true;       // without monsters and fruits

// the page's game goes on for a time, by frames of 1/60 of a second
static void Play(int milliseconds)
{
    for (int time = 0; time < milliseconds; time += 16) {
        if (alone) {
            CStageData::GetInstance()->m_nGhosts = 0;
            CBridge::GetInstance()->m_Settings.m_uFruitsShown = ~0u;
        }
        SoundLoader::GetInstance()->PreUpdate(16);
        CBridge::GetInstance()->OnUpdate(16);
        SoundLoader::GetInstance()->PostUpdate();
    }
}

static void Arrow(int direction)
{
    static const int keys[4] = {0x427, 0x428, 0x425, 0x426};
    SendKeyFromVirtualKeyboard(keys[direction], 0, true);
    SendKeyFromVirtualKeyboard(keys[direction], 0, false);
    Frame();
}

static void Swipe(int x, int y, int dx, int dy)
{
    appTouch((float)x, (float)y, 0, 0);
    Frame();
    for (int i = 1; i <= 4; i++) {
        appTouch((float)(x + dx * i / 4), (float)(y + dy * i / 4), 0, 2);
        Frame();
    }
    appTouch((float)(x + dx), (float)(y + dy), 0, 1);
    Frame();
}

// the first turn on the shortest way from a cell of the map to a pellet, by the tunnels too; -1 for no pellet left
static int WayToPellet(CMaze &maze, int start)
{
    std::vector<int> way(CGameSettings::MAP_SIZE, -1);
    std::vector<int> next(1, start);
    for (size_t i = 0; i < next.size(); i++) {
        CMaze::Point tile = CMaze::VRAM2TilePos(next[i]);
        for (int direction = 0; direction < 4; direction++) {
            static const int steps[4][2] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
            int index = CMaze::TilePos2VRAM(tile.x + steps[direction][0], tile.y + steps[direction][1]);
            if (index == start || way[(size_t)index] != -1 || maze.m_pSettings->m_Vram[index] == CProgressData::TILE_WALL)
                continue;
            way[(size_t)index] = i == 0 ? direction : way[(size_t)next[i]];
            if (CProgressData::IsPellet(maze.m_pSettings->m_Vram[index]))
                return way[(size_t)index];
            next.push_back(index);
        }
    }
    return -1;
}

// a stage is played by steering her to the nearest pellet, time and again. False when it takes over ten minutes.
static bool EatAll(CGameSettings &game, CMaze &maze)
{
    static const int keys[4] = {CBridge::KEY_RIGHT, CBridge::KEY_DOWN, CBridge::KEY_LEFT, CBridge::KEY_UP};
    CBridge *bridge = CBridge::GetInstance();
    for (int frame = 0; frame < 36000 && game.m_nState == CGameLoop::STATE_PLAYING; frame++) {
        int way = WayToPellet(maze, game.m_Puckman.m_nIndex);
        if (way != -1)
            bridge->HandleNonTouch((unsigned int)keys[way]);
        Play(16);
        if (maze.m_pSettings->m_Vram[game.m_Puckman.m_nIndex] == CProgressData::TILE_WALL)
            return false;
    }
    return game.m_nPelletsEaten == game.m_nPellets;
}

// a new game in the first stage, up to where it can be played
static void NewGame()
{
    CStageData::GetInstance()->m_nGhosts = 4;
    CBridge::GetInstance()->FromMenuStartGame();
    Play(4100);
}

// she stays where she is, and cannot be found
static void Hide(CGameSettings &game)
{
    game.m_Puckman.m_uSpeeds[0] = game.m_Puckman.m_uSpeeds[1] = 0;
    game.m_Puckman.m_nX = game.m_Puckman.m_nY = -1000;
    game.m_Puckman.m_nTileX = game.m_Puckman.m_nTileY = -125;
}

static void MonstersPlay()
{
    CBridge *bridge = CBridge::GetInstance();
    CGameSettings &game = bridge->m_Settings;
    CMaze &maze = bridge->m_pGameLoop->m_Maze;
    CGhostAI *ghosts = game.m_pGhosts;

    // out of the nest, by the clock alone, and then three minutes of resting and chasing, never through a wall
    NewGame();
    bool nest = ghosts[0].m_eHome == CGhostAI::HOME_LEFT && ghosts[2].m_eHome == CGhostAI::HOME_WAITS && ghosts[3].m_eHome == CGhostAI::HOME_WAITS;
    int left[4] = {0, 0, 0, 0};
    int changes = 0;
    bool roads = true;
    for (int time = 0; time < 180000; time += 16) {
        Hide(game);
        Play(16);
        for (int i = 0; i < 4; i++) {
            if (ghosts[i].m_eHome != CGhostAI::HOME_LEFT)
                continue;
            left[i] = left[i] == 0 ? time : left[i];
            CMaze::Point tile = CMaze::Pos2TilePos(ghosts[i].m_nX, ghosts[i].m_nY);
            roads = roads && !maze.IsThisTileAWall(tile.x, tile.y) && ((ghosts[i].m_nX & 7) == 4 || (ghosts[i].m_nY & 7) == 4);
        }
        changes = game.m_nChange;
    }
    printf("      left the nest after %d, %d, %d and %d ms; %d changes in 3 minutes\n", left[0], left[1], left[2], left[3], changes);
    check(nest && left[1] != 0 && left[1] < 2000 && left[1] < left[2] && left[2] < left[3], "Monsters: they leave the nest one after another");
    check(roads && 5 <= changes, "Monsters: resting and chasing by turns, on the roads only");

    // the first stage's pellets let Inky and Clyde out
    NewGame();
    Hide(game);
    game.m_nEatenFor[CGhostAI::INKY] = 30;
    Play(3000);
    bool counted = ghosts[2].m_eHome == CGhostAI::HOME_LEFT && ghosts[3].m_eHome == CGhostAI::HOME_WAITS;
    game.m_nEatenFor[CGhostAI::CLYDE] = 60;
    Play(3000);
    check(counted && ghosts[3].m_eHome == CGhostAI::HOME_LEFT, "Monsters: Inky leaves after 30 pellets, Clyde after 60 more");

    // blue: each is caught, its eyes find the nest, and it comes out again
    NewGame();
    int score = game.m_nScore;
    Play(3000);
    game.m_nEatenFor[CGhostAI::INKY] = 30;
    game.m_nEatenFor[CGhostAI::CLYDE] = 60;
    for (int time = 0; time < 20000 && ghosts[3].m_eHome != CGhostAI::HOME_LEFT; time += 16) {
        Hide(game);
        Play(16);
    }
    score = game.m_nScore;
    maze.StartPower();
    bool blue = true, eyes = true;
    static const int scores[4] = {200, 600, 1400, 3000};
    for (const CGhostAI *ghost = ghosts; ghost < ghosts + 4; ghost++)
        blue = blue && ghost->m_bPanic;
    for (int caught = 0; caught < 4; caught++) {
        int i = 0;
        while (i < 3 && (ghosts[i].m_eDead != CGhostAI::DEAD_NOT || !ghosts[i].m_bPanic))
            i++;
        game.m_Puckman.m_nX = ghosts[i].m_nX;
        game.m_Puckman.m_nY = ghosts[i].m_nY;
        int time = 0;
        for (; time < 200 && game.m_nKiller == 0; time += 16)
            Play(16);
        i = game.m_nKiller == 0 ? 0 : game.m_nKiller - 1;
        Hide(game);
        blue = blue && game.m_nKiller != 0 && !game.m_Puckman.m_bDead && game.m_nScore == score + scores[caught];
        Play(1100);
        eyes = eyes && ghosts[i].m_eDead != CGhostAI::DEAD_NOT && game.m_nKiller == 0;
    }
    int back = 0;
    for (; back < 20000 && (ghosts[0].m_eHome != CGhostAI::HOME_LEFT || ghosts[1].m_eHome != CGhostAI::HOME_LEFT || ghosts[2].m_eHome != CGhostAI::HOME_LEFT ||
                            ghosts[3].m_eHome != CGhostAI::HOME_LEFT || ghosts[0].m_bPanic || ghosts[1].m_bPanic || ghosts[2].m_bPanic || ghosts[3].m_bPanic); back += 16) {
        Hide(game);
        Play(16);
        for (int i = 0; i < 4; i++) {
            CMaze::Point tile = CMaze::Pos2TilePos(ghosts[i].m_nX, ghosts[i].m_nY);
            eyes = eyes && (ghosts[i].m_eDead != CGhostAI::DEAD_TO_DOOR || !maze.IsThisTileAWall(tile.x, tile.y));
        }
    }
    printf("      all out again after %d ms\n", back);
    check(blue, "Monsters: blue with a power pellet, and worth 200, 400, 800 and 1600 points");
    check(eyes && back < 20000, "Monsters: the eyes go back into the nest, and come out as monsters");
    maze.StartPower();
    int blueFor = 0;
    for (; ghosts[0].m_bPanic && blueFor < 20000; blueFor += 16) {
        Hide(game);
        Play(16);
    }
    printf("      blue for %d ms\n", blueFor);
    check(7000 < blueFor && blueFor < 8000 && !game.m_Puckman.m_bPower, "Monsters: blue for as long as the first stage has it");

    // she is caught three times, and keeps what she ate
    NewGame();
    int lives = game.m_nLives;
    bool dies = lives == 3;
    int eaten = 0;
    for (int life = 0; life < 3; life++) {
        int time = 0;
        for (; time < 120000 && !game.m_Puckman.m_bDead; time += 16)
            Play(16);
        dies = dies && game.m_Puckman.m_bDead && eaten <= game.m_nPelletsEaten;
        eaten = game.m_nPelletsEaten;
        printf("      caught after %d ms, with %d pellets eaten\n", time, eaten);
        Play(2600);
        dies = dies && game.m_nLives == lives - life - 1 && game.m_nState == (life < 2 ? CGameLoop::STATE_NEW_LIFE + 1 : CGameLoop::STATE_GAME_OVER + 0);
        if (life == 2)
            break;
        Play(2100);
        int pellets = 0;
        for (unsigned char tile : game.m_Vram)
            pellets += CProgressData::IsPellet(tile) ? 1 : 0;
        dies = dies && game.m_nState == CGameLoop::STATE_PLAYING && pellets == game.m_nPellets - game.m_nPelletsEaten && game.m_pGhosts[0].m_eHome == CGhostAI::HOME_LEFT;
    }
    bool over = (game.m_uPaint & CGameLoop::PAINT_GAME_OVER) != 0;
    Play(2100);
    check(dies, "Monsters: caught, she loses a life, and goes on with the pellets that are left");
    check(over && game.m_nLives == 0 && bridge->m_eGoToMenu == CBridge::GO_TO_CONTINUE, "Game over: after the third life, and it can be gone on with");
    LeaderboardSpecific *board = LeaderboardSpecific::m_pKernelModuleInst;
    board->RegisterScore(1, (unsigned int)game.m_nScore);
    unsigned int best = board->GetHighScore(1);
    board->RegisterScore(1, best / 2);
    board->RegisterScore(1, best + 5000);
    LeaderboardSpecific *again = new LeaderboardSpecific();
    again->Start();
    bool kept = again->GetHighScore(1) == best + 5000 && again->m_Scores[1].size() == 3 && again->m_Scores[1][1] == best &&
                again->GetHighScore(0) == 0 && again->GetHighScore(2) == 0;
    delete again;
    LeaderboardSpecific::m_pKernelModuleInst = board;
    check(best == (unsigned int)game.m_nScore && 0 < best && kept, "High score: a game's score is kept once, in the list of its difficulty, the best first");
    bridge->SetGoToMenu(CBridge::GO_TO_NONE);
}

static void FruitPlays()
{
    CBridge *bridge = CBridge::GetInstance();
    CGameSettings &game = bridge->m_Settings;
    CMaze &maze = bridge->m_pGameLoop->m_Maze;
    CFruitAI &fruit = *game.m_pFruit;
    static const int points[] = {100, 200, 500, 700, 1000, 2000, 5000};
    CProgressData *progress = CProgressData::GetInstance();
    bool kinds = progress->GetStage(7).m_Fruits.size() == 7;
    for (int stage = 0; stage < 7; stage++) {
        const std::vector<CProgressData::Fruit> &fruits = progress->GetStage(stage).m_Fruits;
        kinds = kinds && fruits.size() == 1 && fruits[0].m_nScore == points[stage] && bridge->m_pFruits->GetFrameByName(fruits[0].m_sName.c_str()) != -1;
    }
    check(kinds, "Fruit: cherries to a banana in the first seven stages, for 100 to 5000 points, and any of them later");

    NewGame();
    CStageData::GetInstance()->m_nGhosts = 0;
    bool way = true, once = true;
    for (int eaten : {70, 170}) {
        game.m_nPelletsEaten = eaten;
        int time = 0;
        for (; time < 60000 && (time == 0 || game.m_bFruitShown); time += 16) {
            Hide(game);
            Play(16);
            CMaze::Point tile = CMaze::Pos2TilePos(fruit.m_nX, fruit.m_nY);
            way = way && !maze.IsThisTileAWall(tile.x, tile.y) && ((fruit.m_nX & 7) == 4 || (fruit.m_nY & 7) == 4);
        }
        printf("      after %d pellets for %d ms\n", eaten, time);
        way = way && 10000 < time && time < 60000 && CMaze::CheckWrapAround(fruit.m_Tile.x, fruit.m_Tile.y) != 0;
        for (time = 0; time < 1000; time += 16) {
            Hide(game);
            Play(16);
            once = once && !game.m_bFruitShown;
        }
    }
    check(way && once, "Fruit: after 70 and 170 pellets, once each, on the roads from a tunnel to a tunnel");

    NewGame();
    CStageData::GetInstance()->m_nGhosts = 0;
    int before = game.m_nScore;
    game.m_nPelletsEaten = 70;
    Play(16);
    bool shown = game.m_bFruitShown;
    game.m_Puckman.m_nX = 128;      // on her road below the nest, away from any pellet
    int x = game.m_Puckman.m_nX, y = game.m_Puckman.m_nY;
    for (int time = 0; time < 200 && game.m_bFruitShown; time += 16) {
        fruit.m_nX = x;
        fruit.m_nY = y;
        fruit.m_Next = fruit.m_Tile = CMaze::Pos2TilePos(game.m_Puckman.m_nX, game.m_Puckman.m_nY);
        Play(16);
    }
    bool scored = shown && !game.m_bFruitShown && before + 100 <= game.m_nScore && game.m_nScore <= before + 120 &&
                  (game.m_uPaint & CGameLoop::PAINT_FRUIT_SCORE) != 0;
    Play(2100);
    check(scored && (game.m_uPaint & CGameLoop::PAINT_FRUIT_SCORE) == 0, "Fruit: eaten, it is worth 100 points, which are shown for 2 seconds");
}

// one sample of a .wav file made here, 11025 in a second, played as four
static bool MixerWorks()
{
    static const unsigned char wave[] = {'R', 'I', 'F', 'F', 40, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0,
        0x11, 0x2b, 0, 0, 0x22, 0x56, 0, 0, 2, 0, 16, 0, 'd', 'a', 't', 'a', 4, 0, 0, 0, 0x20, 0x4e, 0xe0, 0xb1};    // 20000, -20000
    AudioMixer mixer;
    bool works = mixer.Load(0, wave, sizeof(wave), false, 1.0f) && mixer.Load(1, wave, sizeof(wave), true, 1.0f) &&
                 !mixer.Load(2, wave, 10, false, 1.0f);
    mixer.Play(0);
    mixer.Play(1);
    short samples[16];
    mixer.Mix(samples, 16);
    works = works && samples[0] == 32767 && samples[3] == 32767 && samples[4] == -32768 && samples[7] == -32768 && samples[8] == 20000 &&
            samples[15] == -20000 && !mixer.IsPlaying(0) && mixer.IsPlaying(1);
    mixer.Pause(1);
    mixer.Mix(samples, 16);
    works = works && samples[0] == 0 && !mixer.IsPlaying(1);
    mixer.Resume(1);
    return works && mixer.IsPlaying(1);
}

static void SoundsPlay()
{
    CBridge *bridge = CBridge::GetInstance();
    CGameSettings &game = bridge->m_Settings;
    CMaze &maze = bridge->m_pGameLoop->m_Maze;
    SoundLoader *sounds = SoundLoader::GetInstance();
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    int mode = window->GetSoundMode();
    check(MixerWorks(), "Sound: two at once are added up, and one that repeats goes on");

    window->SetSoundMode(1);
    NewGame();
    Play(1000);
    bool silent = true;
    for (int i = 0; i < SoundLoader::SOUND_COUNT; i++)
        silent = silent && !sounds->IsSoundPlaying(i);
    window->SetSoundMode(0);
    bool all = true;
    for (int i = 0; i < SoundLoader::SOUND_COUNT; i++) {
        sounds->PlaySound(i);
        sounds->PostUpdate();
        sounds->PreUpdate(0);
        all = all && sounds->IsSoundPlaying(i);
        sounds->StopSound(i);
        sounds->PostUpdate();
    }
    check(silent && all, "Sound: all 21 of the game are loaded, and none is heard when they are off");

    CStageData::GetInstance()->m_nGhosts = 4;
    bridge->FromMenuStartGame();
    Play(2000);
    bool start = sounds->IsSoundPlaying(SoundLoader::SOUND_START) && !sounds->IsSoundPlaying(SoundLoader::SOUND_SIREN);
    Play(2300);
    start = start && !sounds->IsSoundPlaying(SoundLoader::SOUND_START);
    bool eats = false;
    for (int time = 0; time < 600; time += 16) {
        Play(16);
        eats = eats || sounds->IsSoundPlaying(SoundLoader::SOUND_EAT_CYCLE);
    }
    for (int time = 0; time < 2000; time += 16) {
        Hide(game);
        Play(16);
    }
    bool siren = sounds->IsSoundPlaying(SoundLoader::SOUND_SIREN) && !sounds->IsSoundPlaying(SoundLoader::SOUND_EAT_CYCLE);
    check(start && eats && siren, "Sound: the tune at the start, eating while she eats, and the siren");
    game.m_nPelletsEaten = game.m_nPellets / 5;
    Play(16);
    bool faster = !sounds->IsSoundPlaying(SoundLoader::SOUND_SIREN) && sounds->IsSoundPlaying(SoundLoader::SOUND_SIREN + 1);
    maze.StartPower();
    bool power = sounds->IsSoundPlaying(SoundLoader::SOUND_POWER) && !sounds->IsSoundPlaying(SoundLoader::SOUND_SIREN + 1);
    game.m_Puckman.m_nX = game.m_pGhosts[0].m_nX;
    game.m_Puckman.m_nY = game.m_pGhosts[0].m_nY;
    for (int time = 0; time < 200 && game.m_nKiller == 0; time += 16)
        Play(16);
    Hide(game);
    Play(32);
    bool caught = sounds->IsSoundPlaying(SoundLoader::SOUND_EAT_GHOST);
    Play(1100);
    caught = caught && sounds->IsSoundPlaying(SoundLoader::SOUND_EYES) && !sounds->IsSoundPlaying(SoundLoader::SOUND_POWER);
    for (int time = 0; time < 20000 && (game.m_Puckman.m_bPower || sounds->IsSoundPlaying(SoundLoader::SOUND_EYES)); time += 16) {
        Hide(game);
        Play(16);
    }
    Play(400);
    bool back = sounds->IsSoundPlaying(SoundLoader::SOUND_SIREN + 1) && !sounds->IsSoundPlaying(SoundLoader::SOUND_POWER);
    check(faster && power && caught && back, "Sound: a faster siren, the power pellet, a monster caught, its eyes, and the siren again");
    bridge->PauseGame();
    sounds->PostUpdate();
    bool pause = sounds->IsSoundPaused(SoundLoader::SOUND_SIREN + 1);
    bridge->FromMenuResumeGame();
    Play(1900);
    pause = pause && sounds->IsSoundPaused(SoundLoader::SOUND_SIREN + 1);
    Play(200);
    check(pause && sounds->IsSoundPlaying(SoundLoader::SOUND_SIREN + 1), "Sound: it waits while the game is paused");
    bridge->SetGoToMenu(CBridge::GO_TO_NONE);
    for (int time = 0; time < 200 && !game.m_Puckman.m_bDead; time += 16) {
        game.m_Puckman.m_nX = game.m_pGhosts[0].m_nX;
        game.m_Puckman.m_nY = game.m_pGhosts[0].m_nY;
        Play(16);
    }
    Play(1000);
    bool dies = sounds->IsSoundPlaying(SoundLoader::SOUND_DIE) && !sounds->IsSoundPlaying(SoundLoader::SOUND_SIREN + 1);
    check(dies, "Sound: caught by a monster");
    sounds->StopAllSounds();
    sounds->PostUpdate();
    window->SetSoundMode(mode);
}

static bool Overlap(const CGameLayoutCommon::Rect &a, const CGameLayoutCommon::Rect &b)
{
    return a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom;
}

// the controls around the maze, for each way to steer and some window sizes
static void ControlsFit(GamePage *page)
{
    static const int sizes[][2] = {{600, 1024}, {1000, 700}, {1920, 1080}, {480, 320}, {720, 1280}, {600, 1024}};
    static const int modes[] = {CONTROL_SWIPE, CONTROL_JOYSTICK, CONTROL_JOYSTICK + 1, CONTROL_JOYSTICK + 2};
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    CBridge *bridge = CBridge::GetInstance();
    CGameLayoutCommon &layout = bridge->m_pGameLoop->m_Layout;
    int mode = window->GetControlMode();
    bool fits = true, turns = true;
    for (int control : modes) {
        window->SetControlMode(control);
        for (const auto &size : sizes) {
            appInitRenderer(size[0], size[1]);
            Frame();
            page->OnPageLoaded();       // for the way to steer, as when the options are left
            Frame();
            CGameLayoutCommon::Rect whole(0, 0, size[0], size[1]);
            const CGameLayoutCommon::Rect &maze = page->m_pMazeWidget->m_Layout;
            const CGameLayoutCommon::Rect &main = control == CONTROL_SWIPE ? layout.m_SwipeText : layout.m_Joystick;
            printf("      steering %d, %dx%d: pause %d,%d to %d,%d, %s %d,%d to %d,%d, stage at %d,%d\n", control, size[0], size[1],
                   layout.m_PauseButton.left, layout.m_PauseButton.top, layout.m_PauseButton.right, layout.m_PauseButton.bottom,
                   control == CONTROL_SWIPE ? "text" : "joystick", main.left, main.top, main.right, main.bottom, layout.m_nStageX, layout.m_nStageY);
            for (const CGameLayoutCommon::Rect *rect : {(const CGameLayoutCommon::Rect *)&layout.m_PauseButton, &main})
                fits = fits && 0 <= rect->left && 0 <= rect->top && rect->right <= whole.right && rect->bottom <= whole.bottom &&
                       rect->left < rect->right && rect->top < rect->bottom && !Overlap(*rect, maze);
            fits = fits && !Overlap(layout.m_PauseButton, main) && 0 <= layout.m_nStageX && layout.m_nStageX < whole.right;
            if (control == CONTROL_SWIPE)
                continue;
            static const struct { int x, y; unsigned int m_uKey; } sides[] = {{2, 1, CBridge::KEY_UP}, {1, 2, CBridge::KEY_LEFT},
                                                                             {2, 3, CBridge::KEY_DOWN}, {3, 2, CBridge::KEY_RIGHT}};
            for (const auto &side : sides) {
                float x = (float)(main.left + (main.right - main.left) * side.x / 4);
                float y = (float)(main.top + (main.bottom - main.top) * side.y / 4);
                appTouch(x, y, 0, 0);
                Frame();
                turns = turns && bridge->m_uKeys == side.m_uKey;
                appTouch(x, y, 0, 1);
                Frame();
            }
        }
    }
    window->SetControlMode(mode);
    page->OnPageLoaded();
    check(fits, "Controls: the pause button, the stage and the joystick or the hint in the window, beside the maze");
    check(turns, "Controls: a touch on each side of the joystick turns her that way");
}

// Ms. Pac-Man in the first stage and the next ones, at the difficulty "normal"
// the page in front has its buttons, one below the other, and the rest of it inside the window, for every size
static bool EndPageFits(const int (&sizes)[5][2], const char *name)
{
    bool fits = true;
    for (const auto &size : sizes) {
        appInitRenderer(size[0], size[1]);
        Frame();
        CustomMenuPage *page = (CustomMenuPage *)PacManTEWindow::GetInstance()->GetGameInstance()->m_pCurrentPage;
        int above = 0;
        printf("      %s %dx%d: buttons", name, size[0], size[1]);
        for (int i = 0; i < page->m_Buttons.Count(); i++) {
            if (page->m_Buttons[i] == nullptr)
                continue;
            int x = 0, y = 0;
            page->m_Buttons[i]->GetAbsolutePosition(x, y);
            int right = x + page->m_Buttons[i]->m_Layout.right - page->m_Buttons[i]->m_Layout.left;
            int bottom = y + page->m_Buttons[i]->m_Layout.bottom - page->m_Buttons[i]->m_Layout.top;
            printf(" %d,%d to %d,%d", x, y, right, bottom);
            fits = fits && above < y && 0 <= x && right <= size[0] && bottom <= size[1];
            above = bottom;
        }
        printf("\n");
    }
    return fits;
}

// the last life is lost, and what follows it
static void LoseGame()
{
    CGameSettings &game = CBridge::GetInstance()->m_Settings;
    game.m_nLives = 0;
    game.m_nState = CGameLoop::STATE_DEAD;
    Play(2100);
    for (int i = 0; i < 20; i++)
        Frame();
}

// the pages after a game, from a game that is played to a new one
static bool GameEnds(const int (&sizes)[5][2], CustomMenuPage *main)
{
    PacManTEAPP *app = PacManTEWindow::GetInstance()->GetGameInstance();
    CBridge *bridge = CBridge::GetInstance();
    CGameSettings &game = bridge->m_Settings;
    LeaderboardSpecific *board = LeaderboardSpecific::m_pKernelModuleInst;
    size_t scores = board->m_Scores[1].size();
    NewGame();
    Play(3000);
    bool goesOn = true;
    for (int left = CBridge::CONTINUES; 0 < left; left--) {
        int score = game.m_nScore, eaten = game.m_nPelletsEaten;
        LoseGame();
        if (!Shows(MenuContinueGamePage::CD)) {
            check(false, "Continue: its page after the last life");
            return false;
        }
        if (left == CBridge::CONTINUES)
            check(EndPageFits(sizes, "continue"), "Continue: its page after the last life, for four window sizes");
        Touch(((CustomMenuPage *)app->m_pCurrentPage)->m_Buttons[0]);
        Play(2200);
        goesOn = goesOn && Shows(GamePage::CD) && game.m_nLives == CProgressData::GetInstance()->m_nLives && bridge->m_nContinues == left - 1 &&
                 game.m_nState == CGameLoop::STATE_PLAYING && score <= game.m_nScore && eaten <= game.m_nPelletsEaten && 0 < score &&
                 (game.m_uPaint & CGameLoop::PAINT_GAME_OVER) == 0;
    }
    check(goesOn && board->m_Scores[1].size() == scores, "Continue: three times, with new lives and the same score and pellets");
    unsigned int best = board->GetHighScore(1);
    LoseGame();
    if (!Shows(MenuResultPage::CD)) {
        check(false, "Results: after the last life of a game gone on with three times");
        return false;
    }
    MenuResultPage *results = (MenuResultPage *)app->m_pCurrentPage;
    check(results->m_nScore == game.m_nScore && results->m_bBest == ((int)best <= game.m_nScore) && board->m_Scores[1].size() == scores + 1,
          "Results: after the last life of a game gone on with three times, and its score is kept");
    check(EndPageFits(sizes, "results"), "Results: for four window sizes");
    Touch(results->m_Buttons[0]);
    bool again = Shows(GamePage::CD) && game.m_nScore == 0 && bridge->m_nContinues == CBridge::CONTINUES;
    NewGame();
    LoseGame();
    Key(KEY_BACK);      // "no"
    again = again && Shows(MenuResultPage::CD);
    Key(KEY_BACK);
    check(again && Shows(MenuMainPage::CD) && app->m_pCurrentPage == main, "Results: \"retry\" starts a new game, and back leads to the main menu");
    Touch(main->m_Buttons[0]);
    Touch(((CustomMenuPage *)app->m_pCurrentPage)->m_Buttons[0]);

    // the last stage is cleared
    NewGame();
    game.m_nLevel = CProgressData::GetInstance()->m_nStages - 1;
    game.m_nState = CGameLoop::STATE_CUTSCENE;
    Play(16);
    for (int i = 0; i < 20; i++)
        Frame();
    bool won = Shows(MenuGameWonPage::CD) && EndPageFits(sizes, "game won");
    if (won)
        Touch(((CustomMenuPage *)app->m_pCurrentPage)->m_Buttons[0]);
    check(won && Shows(MenuResultPage::CD), "Game won: its page after the last stage, for four window sizes, and then the results");
    if (!Shows(MenuResultPage::CD))
        return false;
    Touch(((CustomMenuPage *)app->m_pCurrentPage)->m_Buttons[0]);
    return Shows(GamePage::CD);
}

// the list of achievements, counting them, and telling about one
static void AchievementsWork(CustomMenuPage *main)
{
    PacManTEAPP *app = PacManTEWindow::GetInstance()->GetGameInstance();
    Achievements *achievements = Achievements::m_pKernelModuleInst;
    static const int sizes[][2] = {{1000, 600}, {320, 480}, {1920, 1080}, {600, 1024}};
    Touch(main->m_Buttons[2]);
    Touch(((CustomMenuPage *)app->m_pCurrentPage)->m_Buttons[1]);
    if (!Shows(MenuMyProfileAchievementsPage::CD)) {
        check(false, "Achievements: the profile's second button leads to them");
        return;
    }
    CustomMenuPage *page = (CustomMenuPage *)app->m_pCurrentPage;
    bool fits = true;
    for (const auto &size : sizes) {
        appInitRenderer(size[0], size[1]);
        Frame();
        const auto &area = page->m_pButtonsArea->m_Layout;
        auto &boxes = page->m_pButtonsList->GetChildren();
        int bottom = 0;
        fits = fits && boxes.m_nCount == Achievements::COUNT;
        for (int i = 0; i < boxes.m_nCount; i++) {
            const auto &box = ((NamcoWorks::Grin::Widget *)boxes[i])->m_Layout;
            fits = fits && bottom <= box.top && 0 <= box.left && box.right <= area.right;
            auto &texts = ((NamcoWorks::Grin::Widget *)boxes[i])->GetChildren();
            for (int j = 0; j < texts.m_nCount; j++) {
                const auto &text = ((NamcoWorks::Grin::Widget *)texts[j])->m_Layout;
                fits = fits && 0 <= text.top && text.bottom <= box.bottom - box.top && text.right <= box.right - box.left;
            }
            bottom = box.bottom;
        }
        printf("      achievements %dx%d: %d boxes to %d in %d\n", size[0], size[1], boxes.m_nCount, bottom, area.bottom - area.top);
        fits = fits && area.bottom - area.top < bottom && bottom <= page->m_pButtonsList->m_Layout.bottom - page->m_pButtonsList->m_Layout.top;
    }
    Key(KEY_SELECT);
    Key(KEY_DOWN);
    int top = page->m_pButtonsList->m_Layout.top;
    Key(KEY_BACK);
    Key(KEY_BACK);
    check(fits && top < 0 && Shows(MenuMainPage::CD), "Achievements: all 27 in a list for four window sizes, which scrolls, and back to the main menu");

    for (Achievements::Entry &entry : achievements->m_Entries)
        entry = Achievements::Entry();
    achievements->OnGameStart();
    int cherries = PacManTEWindow::GetInstance()->GetPooledSprite(ResourcesPool::SPRITE_FRUITS)->GetFrameByName("ID1_CHERRIES");
    achievements->OnEatFruit(cherries);
    bool counts = achievements->IsCompleted(Achievements::CHERRY_CHAMP) && !achievements->IsCompleted(Achievements::FRUITASTIC);
    achievements->OnEatFruit(cherries);
    counts = counts && achievements->IsCompleted(Achievements::FRUITASTIC) && achievements->m_Entries[Achievements::MS_FRUIT_FINDER].m_nCount == 2;
    for (int i = 0; i < 16; i++)
        achievements->OnEatGhost(i % 4 + 1);
    counts = counts && achievements->IsCompleted(Achievements::GHOST_WITH_THE_MOST) && achievements->IsCompleted(Achievements::MS_MEAN_STREAK) &&
             achievements->m_Entries[Achievements::MS_GHOST_GORGER].m_nCount == 16;
    achievements->OnStageEnd(1);
    achievements->OnGameEnd(60000);
    counts = counts && achievements->IsCompleted(Achievements::THEY_MEET) && achievements->IsCompleted(Achievements::FIFTY_K_STREAK) &&
             !achievements->IsCompleted(Achievements::BEGINNERS_LUCK) && achievements->GetNewAchievements().size() == 6;
    achievements->ClearNewAchievements();
    achievements->OnStageEnd(1);        // only once
    counts = counts && achievements->GetNewAchievements().empty() && achievements->m_ToShow.empty();
    for (Achievements::Entry &entry : achievements->m_Entries)
        entry = Achievements::Entry();
    achievements->Start();
    counts = counts && achievements->IsCompleted(Achievements::THEY_MEET) && achievements->m_Entries[Achievements::MS_GHOST_GORGER].m_nCount == 16;
    check(counts, "Achievements: fruits, monsters, stages and points count, and are kept in their file");

    achievements->OnStageEnd(0);
    int shown = 0, lowest = -1000;
    bool inside = true;
    for (int i = 0; i < 500; i++) {
        Frame();
        if (achievements->m_pWidget == nullptr)
            continue;
        const auto &box = achievements->m_pWidget->m_Layout;
        shown++;
        lowest = lowest < box.top ? box.top : lowest;
        inside = inside && 0 <= box.left && box.right <= 600;
    }
    printf("      told about one for %d frames, down to %d\n", shown, lowest);
    check(140 <= shown && shown <= 180 && 0 < lowest && inside && achievements->m_pWidget == nullptr,
          "Achievements: one that was reached is shown for two and a half seconds");
    achievements->ClearNewAchievements();
}

// left alone, the main menu leads to the page about who is who, and that to the game playing by itself
static void DemoPlays(CustomMenuPage *main)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    PacManTEAPP *app = window->GetGameInstance();
    CBridge *bridge = CBridge::GetInstance();
    CGameSettings &game = bridge->m_Settings;
    int waited = 0, presented = 0, played = 0, most = 0, turns = 0, direction = -1;
    bool walls = false, quiet = true;
    ((MenuMainPage *)main)->m_nTime = 0;
    for (; waited < 2000 && !Shows(AttractPresentationPage::CD); waited++)
        Frame();
    for (; presented < 5000 && Shows(AttractPresentationPage::CD); presented++)
        Frame();
    int mode = window->GetSoundMode();
    window->SetSoundMode(0);
    for (int i = 0; i < 20 && !Shows(GamePage::CD); i++)
        Frame();
    bool demo = Shows(GamePage::CD) && bridge->m_bDemo;
    size_t reached = Achievements::m_pKernelModuleInst->GetNewAchievements().size();
    for (; played < 2000 && Shows(GamePage::CD); played++) {
        Frame();
        if (!bridge->m_bDemo)
            break;
        walls = walls || game.m_Vram[game.m_Puckman.m_nIndex] == CProgressData::TILE_WALL;
        most = most < game.m_nPelletsEaten ? game.m_nPelletsEaten : most;
        turns += direction != game.m_Puckman.m_nDirection ? 1 : 0;
        direction = game.m_Puckman.m_nDirection;
        for (int sound = 0; sound < SoundLoader::SOUND_COUNT; sound++)
            quiet = quiet && !SoundLoader::GetInstance()->IsSoundPlaying(sound);
    }
    window->SetSoundMode(mode);
    for (int i = 0; i < 20; i++)
        Frame();
    printf("      main menu %d frames, features %d frames, demo %d frames: %d pellets, %d turns\n", waited, presented, played, most, turns);
    check(1500 < waited && waited < 1650 && 500 < presented && presented < 5000, "Demo: the main menu left alone leads to the page about who is who");
    check(demo && !walls && quiet && 10 < most && 5 < turns && played <= 945 && Shows(MenuMainPage::CD) && app->m_pCurrentPage == main &&
              !bridge->m_bDemo && reached == Achievements::m_pKernelModuleInst->GetNewAchievements().size(),
          "Demo: she plays by herself, without sound, for 15 seconds at the most, and the main menu is back");

    String maze = CProgressData::GetInstance()->GetMazeName(0);
    main->DoAction(CustomMenuPage::ACTION_ATTRACT);
    for (int i = 0; i < 20; i++)
        Frame();
    appTouch(300.0f, 500.0f, 0, 0);
    Frame();
    appTouch(300.0f, 500.0f, 0, 1);
    for (int i = 0; i < 20; i++)
        Frame();
    bool hidden = Shows(MenuMainPage::CD) && window->m_bHiddenFirstMaze && !(CProgressData::GetInstance()->GetMazeName(0) == maze);
    printf("      hidden maze: %s\n", CProgressData::GetInstance()->GetMazeName(0).c_str());
    bridge->FromMenuStartGame();
    Play(32);
    hidden = hidden && !window->m_bHiddenFirstMaze;
    bridge->FromMenuAbandonGame();
    check(hidden, "Demo: a touch in its first second leads back, and changes the first stage's maze for one game");
}

// a game is left in the middle, and gone on with as if the program had been started again
static void StoredGameGoesOn(CustomMenuPage *&main)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    PacManTEAPP *app = window->GetGameInstance();
    CBridge *bridge = CBridge::GetInstance();
    CGameSettings &game = bridge->m_Settings;
    unsigned short level = window->GetCurrentLevel();
    window->SetCurrentLevel(PacManTEWindow::EncodeValue(4));
    app->SetPage(new GamePage(), false);
    for (int i = 0; i < 20; i++)
        Frame();
    alone = false;
    Play(9000);
    alone = true;
    int score = game.m_nScore, eaten = game.m_nPelletsEaten, lives = game.m_nLives, state = game.m_nState;
    int herX = game.m_Puckman.m_nX, herY = game.m_Puckman.m_nY, itsX = game.m_pGhosts[2].m_nX, itsY = game.m_pGhosts[2].m_nY;
    std::vector<unsigned char> map(game.m_Vram, game.m_Vram + CGameSettings::MAP_SIZE);
    std::vector<unsigned char> pellets(game.m_PlayerPellets, game.m_PlayerPellets + CGameSettings::MAP_SIZE);
    PacManTEWindow::SaveGameDate();
    printf("      stored in stage %d with %d points and %d pellets eaten\n", game.m_nLevel + 1, score, eaten);
    bool stored = window->m_SaveData.m_bSuspendedGameIsOK && window->GetSavedGameState() == GAME_STATE_PLAYING;

    app->SetPage(new MenuMainPage(), false);
    for (int i = 0; i < 20; i++)
        Frame();
    window->SetCurrentLevel(PacManTEWindow::EncodeValue(0));
    bridge->FromMenuStartGame();        // something else is there
    Play(5000);
    stored = stored && GamePage::GoOnWithStoredGame();
    for (int i = 0; i < 20; i++)
        Frame();
    main = (CustomMenuPage *)app->GetPageFromHistory(MenuMainPage::CD);
    bool same = game.m_nLevel == 4 && game.m_nScore == score && game.m_nPelletsEaten == eaten && game.m_nLives == lives && game.m_nState == state &&
                game.m_Puckman.m_nX == herX && game.m_Puckman.m_nY == herY && game.m_pGhosts[2].m_nX == itsX && game.m_pGhosts[2].m_nY == itsY &&
                memcmp(&map[0], game.m_Vram, map.size()) == 0;
    same = same && memcmp(&pellets[0], game.m_PlayerPellets, pellets.size()) == 0;
    SuspendedGame data;
    memcpy((void *)&data, window->m_SaveData.m_SuspendedGame, sizeof(data));
    // as the original's functions take it: every part with its sum, and the numbers encoded
    bool sums = data.m_nSum == GetSuspendDataSum(data) && data.m_Puckman.m_nSum == GetSuspendDataSum(data.m_Puckman) &&
                data.m_Fruit.m_nSum == GetSuspendDataSum(data.m_Fruit) && data.m_Maze.m_nSum == GetSuspendDataSum(data.m_Maze) &&
                data.m_Settings.m_nSum == GetSuspendDataSum(data.m_Settings);
    for (const GhostAISuspendGameData &ghost : data.m_Ghosts)
        sums = sums && ghost.m_nSum == GetSuspendDataSum(ghost);
    check(sums && data.m_Settings.m_uLevel == PacManTEWindow::EncodeValue(4) && data.m_Puckman.m_nX == herX && data.m_Settings.m_nState == state,
          "Unfinished game: laid out as in the original's file, with its sums");
    check(stored && same && Shows(MenuPausePage::CD), "Unfinished game: as it was, with everyone in their places, on the pause page");
    if (!Shows(MenuPausePage::CD))
        return;
    Touch(((CustomMenuPage *)app->m_pCurrentPage)->m_Buttons[0]);
    Play(4000);
    bool on = Shows(GamePage::CD) && game.m_nLevel == 4 && score <= game.m_nScore && game.m_nState != CGameLoop::STATE_NEW_GAME;
    LoseGame();
    bool question = Shows(MenuContinueGamePage::CD) && window->GetSavedGameState() == GAME_STATE_CONTINUE;
    int points = game.m_nScore;
    PacManTEWindow::SaveGameDate();
    question = question && GamePage::GoOnWithStoredGame();
    for (int i = 0; i < 20; i++)
        Frame();
    main = (CustomMenuPage *)app->GetPageFromHistory(MenuMainPage::CD);
    question = question && Shows(MenuContinueGamePage::CD) && game.m_nScore == points;
    if (question)
        Touch(((CustomMenuPage *)app->m_pCurrentPage)->m_Buttons[0]);
    Play(2200);
    check(on && question && game.m_nState == CGameLoop::STATE_PLAYING && game.m_nScore == points && window->GetSavedGameState() == GAME_STATE_PLAYING,
          "Unfinished game: it goes on, and so does one left at the question about continuing");
    PacManTEWindow::SaveGameDate();
    window->m_SaveData.m_SuspendedGame[300] ^= 1;
    bool damaged = !bridge->CheckStoredGame();
    LoseGame();
    Key(KEY_BACK);
    damaged = damaged && Shows(MenuResultPage::CD) && window->GetSavedGameState() == GAME_STATE_NONE && !GamePage::GoOnWithStoredGame();
    Key(KEY_BACK);
    check(damaged && Shows(MenuMainPage::CD), "Unfinished game: not one that is damaged, and none once it is over");
    window->SetCurrentLevel(level);
}

static bool Plays(GamePage *page)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    CBridge *bridge = CBridge::GetInstance();
    CGameSettings &game = bridge->m_Settings;
    CPuckmanAI &pac = game.m_Puckman;
    CMaze &maze = bridge->m_pGameLoop->m_Maze;
    unsigned short level = window->GetCurrentLevel();
    unsigned short maxLevel = window->GetMaxUnlockedLevel();
    int controls = window->GetControlMode();
    window->SetCurrentLevel(PacManTEWindow::EncodeValue(0));
    window->SetMaxUnlockedLevel(PacManTEWindow::EncodeValue(0));
    page->LoadMaze(0);
    bridge->FromMenuStartGame();
    page->PrepareMazeWidget();
    Play(1900);
    bool hidden = (game.m_uPaint & CGameLoop::PAINT_PUCKMAN) == 0 && (game.m_uPaint & CGameLoop::PAINT_READY) != 0;
    Play(2000);
    bool waits = game.m_nState == CGameLoop::STATE_NEW_GAME + 1 && (game.m_uPaint & CGameLoop::PAINT_PUCKMAN) != 0;
    int startX = pac.m_nX, startY = pac.m_nY;
    Play(80);
    check(hidden && waits && game.m_nState == CGameLoop::STATE_PLAYING && (game.m_uPaint & CGameLoop::PAINT_READY) == 0 && startX == 128 &&
              startY == 204,
          "Playing: \"ready\" for 4 seconds, with her there after 2, in the middle below the nest");

    // to the left without a key, to the wall at the end of the road
    Play(3000);
    CMaze::Point stop = { pac.m_nX, pac.m_nY };
    Play(500);
    bool stopped = pac.m_bStopped && pac.m_nX == stop.x && pac.m_nY == stop.y && startX < stop.x && stop.y == startY &&
                   maze.IsWallBeside(pac.m_nIndex, CStageData::DIRECTION_LEFT);
    Arrow(CStageData::DIRECTION_LEFT);      // into the wall
    Play(500);
    stopped = stopped && pac.m_nX == stop.x;
    printf("      from %d,%d to %d,%d, %d points\n", startX, startY, stop.x, stop.y, game.m_nScore);
    check(stopped && 0 < game.m_nScore && game.m_nScore == game.m_nPelletsEaten * 10, "Playing: she goes left, eats the dots and stops at the wall");

    // back with the arrow key: a step each 10.4 ms, and she moves in 16 of 32 of them
    Arrow(CStageData::DIRECTION_RIGHT);
    int before = pac.m_nX;
    Play(1000);
    int went = before - pac.m_nX;
    printf("      %d eighths of a cell in a second\n", went);
    check(pac.m_nDirection == CStageData::DIRECTION_RIGHT && 44 <= went && went <= 52, "Playing: the arrow key turns her round, at the speed of the first stage");

    window->SetControlMode(CONTROL_SWIPE);
    int width = bridge->m_nWidth, height = bridge->m_nHeight;
    Swipe(width / 2, height / 2, -width / 4, 5);
    bool swiped = bridge->m_uKeys == CBridge::KEY_LEFT;
    Swipe(width / 3, height / 2, 5, -width / 4);
    swiped = swiped && bridge->m_uKeys == CBridge::KEY_UP;
    Swipe(width / 2, height / 2, width / 4, 5);
    swiped = swiped && bridge->m_uKeys == CBridge::KEY_RIGHT;
    Swipe(width / 3, height / 2, 5, width / 4);
    swiped = swiped && bridge->m_uKeys == CBridge::KEY_DOWN;
    Swipe(width / 2, height / 2, 3, 3);
    check(swiped && bridge->m_uKeys == CBridge::KEY_DOWN, "Playing: swipes to the four sides turn her, a short one does not");
    window->SetControlMode(controls);

    // the tunnels: from each side out at the other, and turning round inside
    bool through = true;
    for (int direction : { (int)CStageData::DIRECTION_LEFT, (int)CStageData::DIRECTION_RIGHT }) {
        for (int y = 0; y < 31; y++) {
            CMaze::Point tile = CMaze::EditorTile2GameTile(-1, y);
            if (maze.IsThisTileAWall(tile.x, tile.y))
                continue;
            bool left = direction == CStageData::DIRECTION_LEFT;
            tile = CMaze::EditorTile2GameTile(left ? 1 : 26, y);
            pac.m_nX = tile.x * 8 + 4;
            pac.m_nY = tile.y * 8 + 4;
            pac.m_nTileX = tile.x;
            pac.m_nTileY = tile.y;
            pac.m_nIndex = CMaze::TilePos2VRAM(tile.x, tile.y);
            pac.m_nDirection = direction;
            pac.m_nStepX = left ? 1 : -1;
            pac.m_nStepY = 0;
            bridge->ClearDirectionKeys();
            bool outside = false;
            int time = 0;
            for (; time < 3000 && !(outside && pac.m_nTileX == CMaze::EditorTile2GameTile(left ? 26 : 1, y).x); time += 16) {
                Play(16);
                outside = outside || CMaze::CheckWrapAround(pac.m_nTileX, pac.m_nTileY) != 0;
            }
            through = through && outside && time < 3000 && pac.m_nTileY == tile.y;
        }
    }
    check(through, "Playing: each tunnel leads to the other side, both ways");

    bridge->FromMenuStartGame();
    Play(4000);
    int score = 0;
    int soundMode = window->GetSoundMode();
    bool eaten = true, next = true;
    int scenes = 0, sceneTime = 0, musicTime = 0;
    window->SetSoundMode(0);
    static const char *const mazes[] = {"01", "01", "02a", "02b"};
    for (int stage = 0; stage < 3; stage++) {
        score += game.m_nPellets * 10 + 4 * 40;
        eaten = EatAll(game, maze) && game.m_nScore == score && eaten;
        printf("      stage %d: %d of %d pellets, %d points\n", stage + 1, game.m_nPelletsEaten, game.m_nPellets, game.m_nScore);
        int blinks = 0;
        for (int time = 0; time < 4300; time += 16) {
            bool before = (game.m_uPaint & CGameLoop::PAINT_BLINK_MAZE) != 0;
            Play(16);
            blinks += !before && (game.m_uPaint & CGameLoop::PAINT_BLINK_MAZE) != 0 ? 1 : 0;
            if (bridge->m_pCoffeebreakLoop->IsPlaying())
                scenes = scenes * 10 + stage + 1;
            for (; bridge->m_pCoffeebreakLoop->IsPlaying() && sceneTime < 60000; sceneTime += 16) {
                Play(16);
                musicTime += SoundLoader::GetInstance()->IsSoundPlaying(SoundLoader::SOUND_THEY_MEET) ? 16 : 0;
            }
        }
        String name = String("generic/mazes/mspacman_nbnr_") + String(mazes[stage + 1]) + String(".xml");
        next = next && blinks == 4 && game.m_nLevel == stage + 1 && game.m_nPelletsEaten == 0 && page->m_sMazeName == name && pac.m_nX == startX;
        Play(2000);
        next = next && game.m_nState == CGameLoop::STATE_PLAYING;
    }
    printf("      a scene after stage %d, for %d ms, with music for %d ms\n", scenes, sceneTime, musicTime);
    check(8300 < musicTime && musicTime < 8600, "Scenes: the music plays to its end, in a scene that comes after a stage");
    window->SetSoundMode(soundMode);
    static const struct { int stage, scene; } sceneStages[] = {{0, 0}, {1, 1}, {2, 0}, {4, 2}, {8, 3}, {12, 3}, {16, 3}, {17, 0}, {40, 0}};
    bool types = true;
    for (const auto &type : sceneStages)
        types = types && CProgressData::GetInstance()->GetStage(type.stage).m_nScene == type.scene;
    static const int sceneTimes[3] = {9450, 21120, 6122};
    for (int i = 0; i < 3; i++) {
        bridge->m_pCoffeebreakLoop->Init(i);
        int time = 0;
        for (; bridge->m_pCoffeebreakLoop->IsPlaying() && time < 60000; time += 16) {
            Play(16);
            if (time % 480 == 0)
                bridge->OnPaint(NamcoWorks::System::Rendering::Renderer::m_pKernelModuleInst);
        }
        printf("      scene %d for %d ms\n", i + 1, time);
        types = types && sceneTimes[i] <= time && time <= sceneTimes[i] + 32;
    }
    bridge->m_pCoffeebreakLoop->Init(1);
    Play(1000);
    bridge->PauseGame();
    Play(16);
    check(types && scenes == 2 && 9000 < sceneTime && sceneTime < 11000, "Scenes: after stages 2, 5, 9, 13 and 17, each to its end");
    check(!bridge->m_pCoffeebreakLoop->IsPlaying() && bridge->m_eGoToMenu == CBridge::GO_TO_NONE, "Scenes: back ends one");
    check(eaten, "Playing: three stages with every pellet eaten, never in a wall, 10 points for each and 50 for the big ones");
    check(next && PacManTEWindow::DecodeValue(window->GetMaxUnlockedLevel()) == 3 && PacManTEWindow::DecodeValue(window->GetCurrentLevel()) == 3,
          "Playing: after each the maze blinks four times, the next stage begins, and the start page has it");
    window->SetCurrentLevel(PacManTEWindow::EncodeValue(0));
    page->LoadMaze(0);
    page->PrepareMazeWidget();
    alone = false;
    MonstersPlay();
    FruitPlays();
    SoundsPlay();
    alone = true;
    ControlsFit(page);
    window->SetCurrentLevel(level);
    window->SetMaxUnlockedLevel(maxLevel);
    return failures == 0;
}

// the main menu's buttons are one below the other inside its border, clear of the game's logo and the title's box
static bool MenuFits(MenuMainPage *page)
{
    using NamcoWorks::Grin::Layers::Layer;
    Layer *right = page->m_pBackground->GetLayer("BORDER_CENTER_RIGHT", 0);
    Layer *box = page->m_pBackground->GetLayer("BORDER_TITLE_TOP_CENTER", 0);
    Layer *logo = page->m_pBackground->GetLayer("MENU_GAME_TITLE_LOGO", 0);
    bool wide = page->m_Layout.bottom < page->m_Layout.right;
    bool fits = page->m_nButtons == 4;
    int above = wide ? 0 : logo->GetPosY() + logo->GetHeight();
    printf("      main menu %dx%d: buttons", page->m_Layout.right, page->m_Layout.bottom);
    for (int i = 0; i < 4; i++) {
        int x = 0, y = 0;
        page->m_Buttons[i]->GetAbsolutePosition(x, y);
        int width = page->m_Buttons[i]->m_Layout.right - page->m_Buttons[i]->m_Layout.left;
        int height = page->m_Buttons[i]->m_Layout.bottom - page->m_Buttons[i]->m_Layout.top;
        printf(" %d,%d %dx%d", x, y, width, height);
        fits = fits && above < y && x + width <= right->GetPosX() && (!wide || box->GetPosX() + box->GetWidth() < x);
        above = y + height;
    }
    printf("\n");
    return fits && above < (wide ? page->m_Layout.bottom : box->GetPosY());
}

static void DesktopFunction() {}
static void MobileFunction() {}

// a driver that has every function by its desktop name and by its mobile one
static void *MobileNamesToo(const char *name)
{
    size_t length = strlen(name);
    return 3 < length && strcmp(name + length - 3, "OES") == 0 ? (void *)MobileFunction : (void *)DesktopFunction;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("Usage: starttest \"Ms. Pac-Man.apk\"\n");
        return 2;
    }
    using NamcoWorks::System::Configuration::DeviceProfile;
    GLES11::Load(MobileNamesToo);
    void *const framebuffer[] = {(void *)GLES11::glGenFramebuffersOES, (void *)GLES11::glBindFramebufferOES, (void *)GLES11::glDeleteFramebuffersOES,
                                 (void *)GLES11::glCheckFramebufferStatusOES, (void *)GLES11::glFramebufferTexture2DOES};
    bool desktop = true;
    for (void *function : framebuffer)
        desktop = desktop && function == (void *)DesktopFunction;
    check(desktop, "OpenGL: the desktop's functions for drawing into a texture, from a driver that has the mobile ones too");
    RunGLScenario("");      // only puts the stand-in driver in place
    NamcoWorks::System::Reflection::RegisterClasses();
    initApkManager(argv[1]);
    DeviceProfile::SetLanguageCode("EN");
    DeviceProfile::SetCountryCode("US");
    PacManTEWindow::m_szSaveFile = "starttest.sav";     // not the player's own
    NamcoWorksApi::Streams::RMSStream file(PacManTEWindow::m_szSaveFile);
    String savePath = file.GetRMSPath() + String(PacManTEWindow::m_szSaveFile);
    remove(savePath.c_str());
    LeaderboardSpecific::m_szFileName = "starttest_scores.sav";
    String scoresPath = file.GetRMSPath() + String(LeaderboardSpecific::m_szFileName);
    remove(scoresPath.c_str());
    Achievements::m_szFileName = "starttest_achievements.sav";
    String achievementsPath = file.GetRMSPath() + String(Achievements::m_szFileName);
    remove(achievementsPath.c_str());
    AudioDevice::m_bDisabled = true;
    appInit(600, 1024);
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    ResourcesPool *pool = window->m_pResourcesPool;
    check(window->m_Layout.right == 600 && window->m_Layout.bottom == 1024 && pool->GetResourceCount() == 109,
          "Game start: the main window over the whole desktop, the resource pool read");
    check(window->GetPooledResourceName(ResourcesPool::SPRITE_NAMCO_LOGO).Contains("namcologo_600x1024"),
          "Game start: the logo picked for the window's size");

    int frames = 0;
    while (!Shows(LogoPage::CD) && frames < 10) {
        Frame();
        frames++;
    }
    bool logo = Shows(LogoPage::CD);
    frames = 0;
    while (!Shows(InitialLoadingPage::CD) && frames < 1000) {
        Frame();
        frames++;
    }
    printf("      logo page: %d frames of 16 ms\n", frames);
    check(logo && frames == 252, "Game start: the logo page for 4 seconds, then the loading page");

    for (int i = 0; i < 6000 && window->GetLoadedResourcesCounter() < window->GetResourcesTotalCounter(); i++) {
        Frame();
        Root::SleepThread(10);
    }
    Frame();
    check(window->GetLoadedResourcesCounter() == 109 + 1 && !window->m_bUpdateFontTextures,
          "Game start: every resource loaded by the loading thread, the fonts' textures made");
    for (int i = 0; i < 10 && !Shows(TitlePage::CD); i++)
        Frame();
    check(Shows(TitlePage::CD), "Title page: follows the loading page");
    TitlePage *title = (TitlePage *)window->GetGameInstance()->m_pCurrentPage;
    bool fits = TitleFits(title);
    int shown = 0;
    for (int i = 0; i < 125; i++) {     // two seconds
        Frame();
        shown += title->m_pContinue->IsVisible() ? 1 : 0;
    }
    printf("      text shown in %d of 125 frames\n", shown);
    check(fits && 60 <= shown && shown <= 65, "Title page: the logo and texts in the border, the text to continue blinking each second");
    int sizes[4];
    for (int i = 0; i < 4; i++)
        sizes[i] = window->GetPooledResourceFont(ResourcesPool::FONT_LARGE + i)->GetSize();
    printf("      fonts: %d %d %d %d\n", sizes[0], sizes[1], sizes[2], sizes[3]);
    bool shared = window->GetPooledResourceFont(ResourcesPool::FONT_TITLE) == window->GetPooledResourceFont(ResourcesPool::FONT_LARGE);
    check(shared && sizes[0] == 15 && sizes[1] == 15 && sizes[2] == 18 && sizes[3] == 14, "Game start: the fonts sized for the window (two share a file, and the first one's size)");

    static const struct { int width, height; unsigned int hash; } picks[] = {
        { 600, 1024, 0x708e4b82u },
        { 320, 480, 0x4a519a75u },
        { 480, 800, 0xe6866033u },
        { 800, 1280, 0x0b651730u },
        { 1080, 1920, 0xcf19abd0u },
        { 1600, 2560, 0xd540ba84u },
        { 1024, 600, 0x73dc2bbeu },
        { 1920, 1080, 0x16bbb390u },
        { 900, 900, 0xb4f403cdu },
        { 700, 1000, 0x03b714acu },
        { 200, 150, 0xf3f4ca93u },
    };
    bool same = true;
    for (const auto &pick : picks) {
        unsigned int hash = Picks(pool, pick.width, pick.height);
        same = same && hash == pick.hash;
        printf("      %dx%d: 0x%08x\n", pick.width, pick.height, hash);
    }
    check(same, "Resource pool: the game's picks for 11 window sizes");

    appInitRenderer(1000, 600);
    Frame();
    fits = TitleFits(title);
    appInitRenderer(480, 800);
    Frame();
    fits = TitleFits(title) && fits;
    check(fits && window->m_Layout.right == 480 && window->m_Layout.bottom == 800 &&
              window->GetPooledResourceName(ResourcesPool::SPRITE_NAMCO_LOGO).Contains("namcologo_480x800"),
          "Window size: the window, its pages and the resources follow a new size");

    CustomMenuPage *terms = (CustomMenuPage *)NamcoWorks::Grin::Desktop::m_pInstance->GetModalWidget();
    if (terms == nullptr || !terms->IsKindOf(EULAPopupPage::CD)) {
        check(false, "Terms: asked about over the title page, the first time");
        return 1;
    }
    static const int termsSizes[][2] = {{1000, 600}, {320, 480}, {1920, 1080}, {600, 1024}};
    fits = true;
    for (const auto &size : termsSizes) {
        appInitRenderer(size[0], size[1]);
        Frame();
        NamcoWorks::Grin::Layers::Layer *inner = terms->m_pBackground->GetLayer("POPUP_INNER_BKG_LAYER_NAME", 0);
        int x = 0, y = 0;
        terms->m_Buttons[0]->GetAbsolutePosition(x, y);
        int right = x + terms->m_Buttons[0]->m_Layout.right - terms->m_Buttons[0]->m_Layout.left;
        int bottom = y + terms->m_Buttons[0]->m_Layout.bottom - terms->m_Buttons[0]->m_Layout.top;
        printf("      terms %dx%d: %d,%d %dx%d, button %d,%d to %d,%d\n", size[0], size[1], inner->GetPosX(), inner->GetPosY(), inner->GetWidth(),
               inner->GetHeight(), x, y, right, bottom);
        fits = fits && 0 <= inner->GetPosY() && inner->GetPosX() <= x && right <= inner->GetPosX() + inner->GetWidth() &&
               inner->GetPosY() < y && bottom <= inner->GetPosY() + inner->GetHeight() && inner->GetPosY() + inner->GetHeight() <= size[1];
    }
    bool agreed = !window->GetEulaPopupSeen() && Shows(TitlePage::CD);
    Key(KEY_SELECT);
    check(fits && agreed && window->GetEulaPopupSeen() && NamcoWorks::Grin::Desktop::m_pInstance->GetModalWidget() == nullptr && Shows(TitlePage::CD),
          "Terms: asked about over the title page, the first time, for four window sizes, until agreed to");

    appInitRenderer(600, 1024);
    Frame();
    appTouch(300.0f, 500.0f, 0, 0);
    Frame();
    appTouch(300.0f, 500.0f, 0, 1);
    for (int i = 0; i < 10 && !Shows(MenuMainPage::CD); i++)
        Frame();
    check(Shows(MenuMainPage::CD), "Main menu: a touch on the title page leads to it");

    MenuProbe *menu = new MenuProbe();
    window->GetGameInstance()->SetPage(menu, false);
    for (int i = 0; i < 80; i++)
        Frame();
    fits = MenuFits(menu) && menu->m_LogoColor == NamcoWorksApi::Types::Color(NamcoWorksApi::Types::Color::WHITE);
    check(fits, "Main menu: the four buttons in the border, the picture below them shown in a second");
    bool keys = menu->m_nCurrentButton == 0;
    Key(KEY_UP);
    keys = keys && menu->m_nCurrentButton == 3;
    Key(KEY_DOWN);
    Key(KEY_DOWN);
    keys = keys && menu->m_nCurrentButton == 1 && menu->m_uAsked == 0;
    Key(KEY_SELECT);
    keys = keys && menu->m_uAsked == CustomMenuPage::ACTION_OPTIONS;
    Key(KEY_BACK);
    keys = keys && menu->m_uAsked == CustomMenuPage::ACTION_BACK;
    check(keys, "Main menu: up and down move round the buttons, select presses one, back asks to leave");
    static const unsigned int actions[] = {CustomMenuPage::ACTION_PLAY, CustomMenuPage::ACTION_OPTIONS,
                                           CustomMenuPage::ACTION_PROFILE, CustomMenuPage::ACTION_HELP};
    bool touches = true;
    for (int i = 0; i < 4; i++) {
        menu->m_uAsked = 0;
        Touch(menu->m_Buttons[i]);
        touches = touches && menu->m_uAsked == actions[i] && menu->m_nCurrentButton == i;
    }
    check(touches, "Main menu: a touch on each button asks for its page");
    appInitRenderer(1000, 600);
    Frame();
    fits = MenuFits(menu);
    appInitRenderer(480, 800);
    Frame();
    fits = MenuFits(menu) && fits && menu->m_nCurrentButton == 3;
    check(fits, "Main menu: made again for new window sizes, the same button current");
    appInitRenderer(400, 300);
    Frame();
    int listTop = menu->m_pButtonsList->m_Layout.top;
    Key(KEY_UP);
    Key(KEY_DOWN);
    int scrolled = menu->m_pButtonsList->m_Layout.top;
    printf("      main menu 400x300: the list at %d, then at %d for the last button\n", listTop, scrolled);
    check(scrolled < 0 && scrolled + menu->m_Buttons[3]->m_Layout.bottom <= menu->m_pButtonsArea->m_Layout.bottom,
          "Main menu: the list scrolls to a button that does not show");

    appInitRenderer(600, 1024);
    PacManTEAPP *game = window->GetGameInstance();
    game->ClearPageHistory();
    game->SetPage(new MenuMainPage(), false);
    for (int i = 0; i < 10; i++)
        Frame();
    MenuMainPage *main = (MenuMainPage *)game->m_pCurrentPage;
    Touch(main->m_Buttons[1]);
    if (!Shows(MenuOptionsPage::CD)) {
        check(false, "Options: the main menu's button leads to them");
        return 1;
    }
    MenuOptionsPage *options = (MenuOptionsPage *)game->m_pCurrentPage;
    check(window->GetSoundMode() == 0 && window->GetControlMode() == CONTROL_SWIPE && window->GetSwipeMode() == 1 &&
              window->GetJoystickPosition() == 1 && options->m_Buttons[2] == options->m_pSensitivity,
          "Options: the main menu's button leads to them; sound on, swipes of medium sensitivity at first");
    static const int optionSizes[][2] = {{600, 1024}, {1000, 600}, {320, 480}, {480, 320}, {600, 1024}};
    fits = true;
    for (const auto &size : optionSizes) {
        appInitRenderer(size[0], size[1]);
        Frame();
        fits = OptionsFit(options) && fits;
    }
    check(fits, "Options: each in its button for four window sizes, below its name where it would touch it");
    enum { KEY_LEFT = 0x425, KEY_RIGHT = 0x427 };
    Key(KEY_SELECT);
    bool changes = window->GetSoundMode() == 1;
    Key(KEY_RIGHT);
    changes = changes && window->GetSoundMode() == 0;
    Key(KEY_LEFT);
    changes = changes && window->GetSoundMode() == 1 && options->m_nCurrentButton == 0;
    int sensitivities[3];
    for (int &sensitivity : sensitivities) {
        Touch(options->m_Buttons[2]);
        sensitivity = window->GetSwipeMode();
    }
    changes = changes && sensitivities[0] == 2 && sensitivities[1] == 0 && sensitivities[2] == 1;
    Touch(options->m_Buttons[2]);
    check(changes && window->GetSwipeMode() == 2, "Options: select, left, right and touches move on, round to the first again");
    Touch(options->m_Buttons[1]);
    bool joystick = window->GetControlMode() == CONTROL_JOYSTICK + 1 && options->m_Buttons[2] == options->m_pPosition &&
                    options->m_pPosition->IsVisible() && !options->m_pSensitivity->IsVisible();
    Touch(options->m_Buttons[2]);
    joystick = joystick && window->GetControlMode() == CONTROL_JOYSTICK + 2 && window->GetJoystickPosition() == 2;
    fits = OptionsFit(options);
    check(joystick && fits, "Options: with the joystick its position is in the place of the sensitivity");
    Touch(options->m_Buttons[3]);
    check(Shows(MenuMainPage::CD) && main->m_nCurrentButton == 1, "Options: \"back\" returns to the main menu");
    Touch(main->m_Buttons[0]);
    if (!Shows(MenuTutorialPage::CD)) {
        check(false, "Tutorial: comes before the first game");
        return 1;
    }
    MenuTutorialPage *tutorial = (MenuTutorialPage *)game->m_pCurrentPage;
    int textZone = tutorial->m_pZoneText->m_Layout.bottom - tutorial->m_pZoneText->m_Layout.top;
    bool lit = tutorial->m_pTextGradient->GetHeight() == textZone;
    Key(KEY_DOWN);
    lit = lit && tutorial->m_pTextGradient->GetHeight() == 1 && !tutorial->m_bTextSelected;
    Key(KEY_UP);
    lit = lit && tutorial->m_pTextGradient->GetHeight() == textZone;
    check(lit && window->GetClassicTutorialShown(), "Tutorial: comes before the first game, its text lit while it is selected");
    Key(KEY_BACK);
    check(PacManTEWindow::EncodeValue(11) == 0x6001 && PacManTEWindow::DecodeValue(0x6001) == 11,
          "Start page: the stage's number as the saved state stores it");
    Touch(main->m_Buttons[0]);
    if (!Shows(MenuStartPage::CD)) {
        check(false, "Start page: comes instead from then on");
        return 1;
    }
    MenuStartPage *start = (MenuStartPage *)game->m_pCurrentPage;
    Touch(start->m_pLevel->m_pRightArrow);
    check(start->m_pLevel->m_nCurrentOption == 1 && window->GetDifficultyMode() == 2,
          "Start page: comes instead from then on; only the first stage, and the original's difficulty");
    Key(KEY_BACK);
    window->m_SaveData.m_uMaxLevel = PacManTEWindow::EncodeValue(11);
    window->SetCurrentLevel(PacManTEWindow::EncodeValue(4));
    Touch(main->m_Buttons[0]);
    start = (MenuStartPage *)game->m_pCurrentPage;
    bool stages = start->m_nLevel == 5;
    Touch(start->m_pLevel->m_pLeftArrow);
    stages = stages && start->m_nLevel == 4;
    Touch(start->m_pLevel->m_pRightArrow);
    Touch(start->m_pLevel->m_pRightArrow);
    stages = stages && start->m_nLevel == 6 && start->m_nCurrentButton == 2;
    Touch(start->m_pLevel->m_pText);       // between the icon and the arrows it only becomes the current button
    stages = stages && start->m_nLevel == 6;
    for (int i = 0; i < 6; i++)
        Key(KEY_LEFT);
    stages = stages && start->m_nLevel == 12;
    Key(KEY_RIGHT);
    stages = stages && start->m_nLevel == 1;
    Key(KEY_LEFT);
    check(stages && PacManTEWindow::DecodeValue(window->GetCurrentLevel()) == 11,
          "Start page: the arrows and keys go through the stages reached, and round");
    Touch(start->m_Buttons[1]);
    Touch(start->m_Buttons[1]);
    check(window->GetDifficultyMode() == 1, "Start page: the difficulty goes from original to easy, then normal");
    fits = true;
    for (const auto &size : optionSizes) {
        appInitRenderer(size[0], size[1]);
        Frame();
        fits = LevelFits(start) && start->m_pLevel->m_nCurrentOption == 12 && fits;
    }
    check(fits, "Start page: the stage in its button for four window sizes");
    Touch(start->m_Buttons[0]);
    if (!Shows(GamePage::CD)) {
        check(false, "Game: the start page leads to it");
        return 1;
    }
    GamePage *play = (GamePage *)game->m_pCurrentPage;
    check(window->m_SaveData.m_uLastGameType == 1 && play->m_eGameType == 1 && play->m_sMazeName == "generic/mazes/mspacman_nbnr_04.xml",
          "Game: the start page leads to it, with the difficulty and the maze of the stage chosen");
    static const int gameSizes[][2] = {{600, 1024}, {1000, 700}, {1920, 1080}, {320, 480}, {480, 320}, {600, 600}, {600, 1024}};
    fits = true;
    for (const auto &size : gameSizes) {
        appInitRenderer(size[0], size[1]);
        Frame();
        fits = GameFits(play) && fits;
    }
    check(fits, "Game: the maze and its map in the same place, with room for the controls, for six window sizes");
    // the arcade game's mazes, by the stages they are in, and how many pellets those have
    static const struct { int stage, pellets, tunnels; } mazes[] = {{0, 224, 2}, {1, 224, 2}, {2, 244, 2}, {4, 244, 2}, {5, 242, 1}, {8, 242, 1},
                                                                   {9, 238, 2}, {12, 238, 2}, {13, 242, 1}, {17, 238, 2}};
    CProgressData *progress = CProgressData::GetInstance();
    CMaze &map = CBridge::GetInstance()->m_pGameLoop->m_Maze;
    bool right = progress->LoadProgressFromFile("generic/progress_info/progress_classic_original.txt");
    for (const auto &maze : mazes) {
        play->LoadMaze(maze.stage);
        CBridge::GetInstance()->FromMenuStartGame();
        CBridge::GetInstance()->OnUpdate(0);
        play->OnPageLoaded();
        Frame();
        int reached = ReachablePellets(map);
        int openings = 0;
        for (int y = 0; y < 31; y++) {
            CMaze::Point tile = CMaze::EditorTile2GameTile(-1, y);
            openings += map.IsThisTileAWall(tile.x, tile.y) ? 0 : 1;
        }
        printf("      stage %d: %s, %d pellets, %d in reach, %d tunnels, %d power pellets\n", maze.stage + 1, play->m_sMazeName.c_str(),
               map.m_nPellets, reached, openings, (int)map.m_PowerPellets.size());
        right = right && map.m_nPellets == maze.pellets && reached == maze.pellets && openings == maze.tunnels && map.m_PowerPellets.size() == 4;
    }
    check(right, "Mazes: the arcade game's four, with their pellets, all in reach, and tunnels");
    bool all = true;
    static const char *const progressFiles[] = {"easy", "normal", "original"};
    for (const char *file : progressFiles) {
        String name = String("generic/progress_info/progress_classic_") + String(file) + String(".txt");
        all = progress->LoadProgressFromFile(name.c_str()) && all;
        for (int stage = 0; stage < 256; stage++) {
            Maze maze;
            all = maze.Load(progress->GetMazeName(stage)) && maze.m_nWidth == 28 && maze.m_nHeight == 31 && maze.m_Cells.size() == 31 &&
                  maze.m_Tileset.m_Colors[MAZE_NORMAL].size() == 9 && maze.m_Tileset.m_Colors[MAZE_BLINK].size() == 9 && all;
        }
    }
    check(all && progress->GetStageID(36) == 36 && progress->GetStageID(37) == 21 && progress->GetStageID(52) == 36 &&
              progress->GetStageID(53) == 21 && progress->GetMazeName(131) == "generic/mazes/mspacman_nbnr_132-33.xml" &&
              progress->GetMazeName(133) == "generic/mazes/mspacman_nbnr_134.xml",
          "Mazes: each of the 256 stages has one for every difficulty; from stage 38 they go round, but for stages 132 and 134");
    if (!progress->LoadProgressFromFile("generic/progress_info/progress_classic_normal.txt") || !Plays(play))
        return 1;
    CBridge *bridge = CBridge::GetInstance();
    CGameSettings &settings = bridge->m_Settings;
    if (!GameEnds(optionSizes, main))
        return 1;
    NewGame();
    Key(KEY_BACK);
    check(Shows(MenuPausePage::CD), "Pause: back leads to its page");
    if (!Shows(MenuPausePage::CD))
        return 1;
    int pausedX = settings.m_Puckman.m_nX;
    CustomMenuPage *pause = (CustomMenuPage *)game->m_pCurrentPage;
    Touch(pause->m_Buttons[1]);
    bool pages = Shows(MenuOptionsPage::CD);
    Key(KEY_BACK);
    Touch(pause->m_Buttons[4]);
    pages = pages && Shows(MenuHelpPage::CD);
    Key(KEY_BACK);
    check(pages && Shows(MenuPausePage::CD), "Pause: its buttons lead to the options and the help, and back");
    Touch(pause->m_Buttons[0]);
    bool waits = Shows(GamePage::CD) && 0 < bridge->m_nResumeTime && settings.m_Puckman.m_nX == pausedX;
    Play(2200);
    check(waits && bridge->m_nResumeTime <= 0 && settings.m_Puckman.m_nX != pausedX, "Pause: the game stands still, and goes on two seconds after \"resume\"");
    const CGameLayoutCommon::Rect button = bridge->m_pGameLoop->m_Layout.m_PauseButton;
    float buttonX = (float)(button.left + button.right) / 2.0f, buttonY = (float)(button.top + button.bottom) / 2.0f;
    appTouch(buttonX, buttonY, 0, 0);
    Frame();
    bool pressed = bridge->m_pGameLoop->m_Layout.m_bPausePressed && Shows(GamePage::CD);
    appTouch(buttonX, buttonY, 0, 1);
    for (int i = 0; i < 20; i++)
        Frame();
    check(pressed && Shows(MenuPausePage::CD), "Pause: by its button, when it is let go");
    pause = (CustomMenuPage *)game->m_pCurrentPage;
    Touch(pause->m_Buttons[3]);
    CustomMenuPage *leave = (CustomMenuPage *)NamcoWorks::Grin::Desktop::m_pInstance->GetModalWidget();
    bool question = leave != nullptr && leave->IsKindOf(MenuQuitGameConfirmPage::CD) && leave->m_nCurrentButton == 1;
    if (question)
        Touch(leave->m_Buttons[1]);
    question = question && Shows(MenuPausePage::CD) && NamcoWorks::Grin::Desktop::m_pInstance->GetModalWidget() == nullptr;
    Touch(pause->m_Buttons[3]);
    leave = (CustomMenuPage *)NamcoWorks::Grin::Desktop::m_pInstance->GetModalWidget();
    if (leave != nullptr)
        Touch(leave->m_Buttons[0]);
    check(question && Shows(MenuMainPage::CD) && game->m_pCurrentPage == main, "Pause: leaving the game asks first, then returns to the main menu");
    if (!Shows(MenuMainPage::CD))
        return 1;
    Touch(main->m_Buttons[0]);
    if (!Shows(MenuStartPage::CD)) {
        check(false, "Start page: again after a game");
        return 1;
    }
    start = (MenuStartPage *)game->m_pCurrentPage;
    check(start->m_pLevel->m_nCurrentOption == 12, "Start page: again after a game, with the stage chosen before");
    Touch(start->m_Buttons[3]);
    check(Shows(MenuMainPage::CD) && main->m_nCurrentButton == 0, "Start page: \"back\" returns to the main menu");
    Touch(main->m_Buttons[2]);
    bool profile = Shows(MenuMyProfilePage::CD);
    if (profile) {
        Touch(((CustomMenuPage *)game->m_pCurrentPage)->m_Buttons[0]);
        profile = Shows(MenuMyProfileHighscorePage::CD);
    }
    check(profile, "Profile: the main menu's button leads to it, and its first one to the high scores");
    if (!profile)
        return 1;
    fits = true;
    CustomMenuPage *table = (CustomMenuPage *)game->m_pCurrentPage;
    for (const auto &size : optionSizes) {
        appInitRenderer(size[0], size[1]);
        Frame();
        const auto &area = table->m_pButtonsArea->m_Layout;
        int x = 0, y = 0;
        table->m_Buttons[0]->GetAbsolutePosition(x, y);
        printf("      high scores %dx%d: table %d,%d to %d,%d, button at %d,%d\n", size[0], size[1], area.left, area.top, area.right, area.bottom, x, y);
        fits = fits && area.top < area.bottom && 0 <= area.left && area.right <= size[0] && y < size[1] && 0 <= x;
    }
    Touch(table->m_Buttons[0]);
    fits = fits && Shows(MenuMyProfilePage::CD);
    Key(KEY_BACK);
    check(fits && Shows(MenuMainPage::CD), "High scores: the table and its button for four window sizes, and back to the main menu");
    AchievementsWork(main);
    DemoPlays(main);
    CustomMenuPage *menuPage = main;
    StoredGameGoesOn(menuPage);
    main = (MenuMainPage *)menuPage;
    if (!Shows(MenuMainPage::CD) || game->m_pCurrentPage != main)
        return 1;
    Touch(main->m_Buttons[3]);
    check(Shows(MenuHelpPage::CD), "Help: the main menu's button leads to it");
    MenuHelpPage *help = (MenuHelpPage *)game->m_pCurrentPage;
    int textHeight = help->m_pScrollableText->GetTextHeight();
    int placeHeight = help->m_pScrollableText->m_Layout.bottom - help->m_pScrollableText->m_Layout.top;
    Key(KEY_DOWN);
    bool held = !help->m_bTextSelected;     // the button is
    Key(KEY_UP);
    Key(KEY_SELECT);
    held = held && help->m_bTextSelected && help->m_bTextHeld;
    Key(KEY_DOWN);
    Key(KEY_DOWN);
    int textTop = help->m_pScrollableText->m_pText->m_Layout.top;
    printf("      help: a text %d high in %d, scrolled to %d\n", textHeight, placeHeight, textTop);
    check(held && placeHeight * 4 < textHeight && textTop < 0, "Help: select takes hold of the text, and down scrolls it");
    appInitRenderer(1000, 600);
    Frame();
    Key(KEY_BACK);
    check(Shows(MenuMainPage::CD) && game->m_pCurrentPage == main && main->m_nCurrentButton == 3,
          "Help: back returns to the main menu, on the same button");

    using NamcoWorks::Grin::Desktop;
    Key(KEY_BACK);
    CustomMenuPage *popup = (CustomMenuPage *)Desktop::m_pInstance->GetModalWidget();
    bool asks = popup != nullptr && popup->IsKindOf(MenuQuitAppConfirmPage::CD) && popup->m_nCurrentButton == 1;
    check(asks && !main->IsEnabled(), "Quit question: back on the main menu asks, with \"no\" current");
    if (!asks)
        return 1;
    static const int popupSizes[][2] = {{600, 1024}, {1000, 600}, {320, 480}, {400, 300}};
    fits = true;
    for (const auto &size : popupSizes) {
        appInitRenderer(size[0], size[1]);
        Frame();
        NamcoWorks::Grin::Layers::Layer *inner = popup->m_pBackground->GetLayer("POPUP_INNER_BKG_LAYER_NAME", 0);
        int inside = inner->GetPosX();
        printf("      quit question %dx%d: %d,%d %dx%d, buttons", size[0], size[1], inside, inner->GetPosY(), inner->GetWidth(), inner->GetHeight());
        for (int i = 0; i < 2; i++) {
            int x = 0, y = 0;
            popup->m_Buttons[i]->GetAbsolutePosition(x, y);
            int right = x + popup->m_Buttons[i]->m_Layout.right - popup->m_Buttons[i]->m_Layout.left;
            int bottom = y + popup->m_Buttons[i]->m_Layout.bottom - popup->m_Buttons[i]->m_Layout.top;
            printf(" %d,%d to %d,%d", x, y, right, bottom);
            fits = fits && inside <= x && inner->GetPosY() < y && bottom <= inner->GetPosY() + inner->GetHeight();
            inside = right;
        }
        printf("\n");
        fits = fits && inside <= inner->GetPosX() + inner->GetWidth() && 0 <= inner->GetPosY();
    }
    check(fits, "Quit question: its buttons side by side inside it, for four window sizes");
    Touch(popup->m_Buttons[1]);
    check(Desktop::m_pInstance->GetModalWidget() == nullptr && main->IsEnabled() && !Root::m_bNeedToShutdown,
          "Quit question: \"no\" closes it, and the main menu goes on");
    Key(KEY_BACK);
    SendKeyFromVirtualKeyboard(0x425, 0, false);    // left, to "yes"
    Frame();
    SendKeyFromVirtualKeyboard(KEY_SELECT, 0, false);
    for (int i = 0; i < 30 && !Root::m_bNeedToShutdown; i++)
        Frame();
    bool asked = Root::m_bNeedToShutdown;
    Root::Shutdown(true);
    UnloadModulesAndProcesses();
    check(asked && PacManTEWindow::GetInstance() == nullptr, "Shutdown: asked for by the \"yes\" of the quit question, everything stopped and deleted");
    GameSaveStruct saved;
    SaveGame saveGame{String(PacManTEWindow::m_szSaveFile)};
    check(saveGame.Load(&saved) == SaveGame::LOADED && saved.m_uSoundMode == 1 && saved.m_uSwipeMode == 2 &&
              saved.m_uControlMode == CONTROL_JOYSTICK + 2 && saved.m_uJoystickPosition == 2 && saved.m_nSessions == 1 &&
              saved.m_uDifficulty == 1 && saved.m_bClassicTutorialShown && saved.m_bEulaSeen && saved.m_uGameState == GAME_STATE_NONE && saved.m_uCurrentLevel == PacManTEWindow::EncodeValue(11),
          "Save file: the options, the difficulty and the stage as they were left, and one session");
    file.Open(NamcoWorksApi::Streams::RMSStream::OPEN_WRITE);
    file.WriteInt32(SaveGame::VERSION);
    file.Close();
    check(saveGame.Load(&saved) == SaveGame::LOADED_DEFAULTS && saved.m_uSoundMode == 0 && saved.m_uSwipeMode == 1 &&
              saveGame.Load(&saved) == SaveGame::LOADED,
          "Save file: one cut short gives the settings of a new game, and is written again");
    remove(savePath.c_str());
    remove(scoresPath.c_str());
    remove(achievementsPath.c_str());
    delete NamcoWorksApi::Streams::ApkManager::m_pInstance;
    printf("%s\n", failures == 0 ? "All checks passed." : "Some checks failed.");
    return failures == 0 ? 0 : 1;
}
