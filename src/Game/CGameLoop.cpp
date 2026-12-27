// CGameLoop, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CGameLoop.h"
#include "Game/Achievements.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/GamePage.h"
#include "Game/LeaderboardSpecific.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/SoundLoader.h"
#include "Game/Camera.h"
#include "Mods/Effects.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorksApi/Math/Utils.h"
#include <algorithm>
#include <cstdlib>
#include <string>

using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Color;

// 0x2c4e9c
CGameLoop::CGameLoop(CGameSettings *settings) : m_pSettings(settings), m_Maze(settings)
{
    m_pSettings->m_pGhosts = m_Ghosts;
    m_pSettings->m_pFruit = &m_Fruit;
}

// part of 0x4317a0, with CGameSettings::Init: a new game, from the stage in the stage data
void CGameLoop::Init()
{
    m_pSettings->m_nScore = 0;
    m_pSettings->m_nGhostRun = m_pSettings->m_nFruitRun = m_pSettings->m_nStageRun = m_pSettings->m_nLivesLeft = 0;
    m_pSettings->m_bFruitEaten = false;
    m_pSettings->m_bStageWithoutDeath = true;
    m_pSettings->m_nLives = CProgressData::GetInstance()->m_nLives;
    m_pSettings->m_nExtraLives = 0;
    m_pSettings->m_bShowAllLives = true;
    m_pSettings->m_nLevel = CBridge::GetInstance()->m_bDemo ? 0 : PacManTEWindow::DecodeValue(PacManTEWindow::GetInstance()->GetCurrentLevel());
    m_pSettings->m_nState = STATE_NEW_GAME;
    m_pSettings->m_Tasks.clear();
    m_pSettings->m_uPaint = 0;
    m_pSettings->m_nBlinkTime = 0;
    m_pSettings->m_uStepBit = 1;
    m_pSettings->m_nStepTime = 0;
    m_Layout.m_fArrowTime = 0.0f;
    SoundLoader::GetInstance()->StopAllSounds();
    m_Maze.Init();
    InitFruitDataForTheCurrentStage();
}

// ---------------------------------------------------------------- the game's course

// 0x2c4edc
void CGameLoop::AddScheduledTask(int task, int time)
{
    m_pSettings->m_Tasks.push_back({ task, time });
}

// 0x2ec66c, as far as these tasks go
void CGameLoop::ExecuteTask(int task)
{
    switch (task) {
    case TASK_NEXT_STATE:
        m_pSettings->m_nState = m_pSettings->m_nState + 1;
        if (m_pSettings->m_nState == STATE_PLAYING)     // only for the first life; the others come by STATE_START_PLAYING or STATE_NEXT_LIFE
            Scripts::OnPlay();
        break;
    case TASK_HIDE_FRUIT_SCORE:
        m_pSettings->m_uPaint &= ~PAINT_FRUIT_SCORE;
        break;
    case TASK_HIDE_READY:
        m_pSettings->m_uPaint &= ~PAINT_READY;
        break;
    case TASK_HIDE_PLAYER:
        m_pSettings->m_uPaint &= ~PAINT_PLAYER;
        break;
    case TASK_SHOW_CHARACTERS:
        m_pSettings->m_uPaint |= PAINT_PUCKMAN | PAINT_GHOSTS;
        break;
    case TASK_HIDE_LIFE:
        m_pSettings->m_bShowAllLives = false;
        break;
    case TASK_NEXT_KILL_PHASE:
        m_pSettings->m_nKillPhase = m_pSettings->m_nKillPhase + 1;
        break;
    }
}

// 0x431d70: the tasks that are due, and then what the state asks for
void CGameLoop::FrameProc(int ticks)
{
    Effects::Update(ticks);
    std::vector<TTask> &tasks = m_pSettings->m_Tasks;
    for (size_t i = 0; i < tasks.size();) {
        tasks[i].m_nTime = tasks[i].m_nTime - ticks;
        if (0 < tasks[i].m_nTime) {
            i++;
            continue;
        }
        int task = tasks[i].m_nTask;
        tasks.erase(tasks.begin() + (int)i);
        ExecuteTask(task);
    }
    int state = m_pSettings->m_nState;
    if (STATE_FIRST_BLINK <= state && state <= STATE_LAST_BLINK + 2 && state % 2 == 0) {
        if (state % 4 == STATE_FIRST_BLINK % 4)
            ChangeCRAM();
        else
            RestoreCRAM();
        return;
    }
    switch (state) {
    case STATE_NEW_GAME:
        InitPlayerLevelData();
        break;
    case STATE_PLAYING:
        m_Maze.Run(Effects::GetGameTime(ticks));
        break;
    case STATE_DEAD:
        CleanupDeadPac();
        break;
    case STATE_ENDED:       // 0x2ec44c (AskForContinue)
        SoundLoader::GetInstance()->StopAllSounds();
        m_pSettings->m_nState = state + 1;      // once
        CBridge::GetInstance()->SetGoToMenu(0 < CBridge::GetInstance()->m_nContinues ? CBridge::GO_TO_CONTINUE : CBridge::GO_TO_GAME_RESULTS);
        break;
    case STATE_NEW_LIFE:
        InitLevelAndDifficulty();
        break;
    case STATE_CLEARED:     // 0x2e9fc8 (ClearCompletedLevel)
        SoundLoader::GetInstance()->StopAllSounds();
        m_pSettings->m_uPaint &= ~PAINT_GHOSTS;
        AddScheduledTask(TASK_NEXT_STATE, 2000);
        m_pSettings->m_nState = state + 1;
        Achievements::m_pKernelModuleInst->OnStageEnd(m_pSettings->m_nLevel);
        Scripts::OnStageCleared(m_pSettings->m_nLevel);
        break;
    case STATE_CUTSCENE:    // 0x431c44 (PlayCutscene): some stages have one after them
        m_pSettings->m_uPaint &= ~PAINT_PUCKMAN;
        m_pSettings->m_nState = STATE_NEXT_STAGE;
        if (0 < CProgressData::GetInstance()->GetStage(m_pSettings->m_nLevel).m_nScene && !IsLastStage())
            CBridge::GetInstance()->m_pCoffeebreakLoop->Init(CProgressData::GetInstance()->GetStage(m_pSettings->m_nLevel).m_nScene - 1);
        PrepareNextLevelData();
        break;
    case STATE_NEXT_STAGE:  // 0x2e9e78 (PrepareNextLevelDataAfterCutscene)
        m_pSettings->m_nState = STATE_NEW_STAGE;
        Achievements::m_pKernelModuleInst->OnStageStart(m_pSettings->m_nLevel);
        Scripts::OnStage(m_pSettings->m_nLevel);
        break;
    case STATE_NEW_STAGE:
        InitLevelAndDifficulty();
        break;
    case STATE_NEXT_LIFE:
    case STATE_START_PLAYING:
        m_pSettings->m_nState = STATE_PLAYING;
        Scripts::OnPlay();
        if (!CBridge::GetInstance()->m_bDemo)
            PacManTEWindow::SaveGameDate();
        break;
    }
}

// 0x2e9bf0
void CGameLoop::InitPlayerLevelData()
{
    m_Maze.InitGameState();
    m_Maze.SetDifficultySettings();
    m_Maze.InitPlayersLevelData();
    m_Maze.ClearVRAM();
    m_Maze.DrawGameLevel();
    m_Maze.InitPellets();
    m_Maze.m_bPowerPelletsShown = true;
    m_pSettings->m_uPaint |= PAINT_MAZE | PAINT_POWER_PELLETS | PAINT_PLAYER | PAINT_READY | PAINT_HIGH_SCORE | PAINT_SCORE | PAINT_ROUND | PAINT_LIVES;
    m_Maze.InitCharacterState();
    Scripts::OnLife(m_pSettings->m_nLives);
    AddScheduledTask(TASK_NEXT_STATE, 3966);
    AddScheduledTask(TASK_HIDE_READY, 3966);
    AddScheduledTask(TASK_HIDE_PLAYER, 2000);
    AddScheduledTask(TASK_HIDE_LIFE, 2000);
    AddScheduledTask(TASK_SHOW_CHARACTERS, 2000);
    SoundLoader::GetInstance()->PlaySound(SoundLoader::SOUND_START);
    Achievements::m_pKernelModuleInst->OnStageStart(m_pSettings->m_nLevel);
    Scripts::OnStage(m_pSettings->m_nLevel);
    PacManTEWindow::GetInstance()->m_bHiddenFirstMaze = false;      // for one game
    m_pSettings->m_nState = m_pSettings->m_nState + 1;
}

// 0x2c8ef4
void CGameLoop::InitLevelAndDifficulty()
{
    m_Maze.m_bPowerPelletsShown = true;
    m_Maze.InitGameState();
    m_Maze.SetDifficultySettings();
    m_Maze.ClearVRAM();
    m_Maze.DrawGameLevel();
    m_Maze.DrawPlayerPellets();
    m_Maze.InitCharacterState();
    Scripts::OnLife(m_pSettings->m_nLives);
    m_pSettings->m_uPaint &= ~(PAINT_BLINK_MAZE | PAINT_MAZE_AFTER_BLINK);
    m_pSettings->m_uPaint |= PAINT_MAZE | PAINT_POWER_PELLETS | PAINT_PUCKMAN | PAINT_GHOSTS | PAINT_READY | PAINT_HIGH_SCORE |
                             PAINT_SCORE | PAINT_ROUND | PAINT_LIVES;
    AddScheduledTask(TASK_NEXT_STATE, 2000);
    AddScheduledTask(TASK_HIDE_READY, 2000);
    m_pSettings->m_nState = m_pSettings->m_nState + 1;
}

// 0x2fd4d0: any of the stage's
void CGameLoop::InitFruitDataForTheCurrentStage()
{
    const std::vector<CProgressData::Fruit> &fruits = CProgressData::GetInstance()->GetStage(m_pSettings->m_nLevel).m_Fruits;
    const CProgressData::Fruit &fruit = fruits[(size_t)NamcoWorksApi::Math::Rand::GenInt((int)fruits.size())];
    NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite =
        PacManTEWindow::GetInstance()->GetPooledSprite(ResourcesPool::SPRITE_FRUITS);
    m_pSettings->m_nFruitScore = fruit.m_nScore;
    m_pSettings->m_nFruit = atoi(fruit.m_sName.c_str() + 2) - 1;     // as in "ID1_CHERRIES"; the list has them in this order
    m_pSettings->m_nFruitFrame = sprite->GetFrameByName(fruit.m_sName.c_str());
}

// 0x2ec8f0: neither the fruit nor its score
void CGameLoop::ClearFruitTask()
{
    std::vector<TTask> &tasks = m_pSettings->m_Tasks;
    tasks.erase(std::remove_if(tasks.begin(), tasks.end(), [](const TTask &task) { return task.m_nTask == TASK_HIDE_FRUIT_SCORE; }), tasks.end());
    m_pSettings->m_bFruitEaten = m_pSettings->m_bFruitEaten && !m_pSettings->m_bFruitShown;
    m_pSettings->m_bFruitShown = false;
    m_pSettings->m_uPaint &= ~PAINT_FRUIT_SCORE;
}

// 0x2cb564: what is heard now: eyes on their way home, a power pellet, or the siren
void CGameLoop::PostEyesSound()
{
    SoundLoader *sounds = SoundLoader::GetInstance();
    bool eyes = false;
    for (const CGhostAI &ghost : m_Ghosts)
        eyes = eyes || ghost.m_eDead != CGhostAI::DEAD_NOT;
    if (eyes) {
        sounds->PlayIfSilent(SoundLoader::SOUND_EYES);
        return;
    }
    sounds->StopSound(SoundLoader::SOUND_EYES);
    bool blue = false;
    for (const CGhostAI &ghost : m_Ghosts)
        blue = blue || ghost.m_bPanic;
    if (m_pSettings->m_Puckman.m_bPower && blue)
        sounds->PlayIfSilent(SoundLoader::SOUND_POWER);
    else
        m_Maze.PlaySiren();
}

// 0x2ec9d0: the short sounds end, the others wait
void CGameLoop::PauseGame()
{
    static const int ends[] = { SoundLoader::SOUND_START, SoundLoader::SOUND_DIE, SoundLoader::SOUND_EAT_CYCLE, SoundLoader::SOUND_EAT_FAT, SoundLoader::SOUND_EAT_GHOST,
                                SoundLoader::SOUND_FRUIT, SoundLoader::SOUND_EXTRA_LIFE, SoundLoader::SOUND_EAT_OPEN };
    ExecuteTask(TASK_HIDE_PLAYER);
    for (int sound : ends)
        SoundLoader::GetInstance()->StopSound(sound);
    SoundLoader::GetInstance()->PauseSounds();
    Scripts::OnPause(true);
}

// 0x2ec344: goes on with the next life, or the game is over
void CGameLoop::CleanupDeadPac()
{
    m_pSettings->m_Tasks.clear();
    m_pSettings->m_bAfterDeath = true;
    m_Maze.SavePelletsConfiguration();
    if (0 < m_pSettings->m_nLives) {
        m_pSettings->m_nState = STATE_NEW_LIFE;
        return;
    }
    m_pSettings->m_uPaint |= PAINT_GAME_OVER | PAINT_POWER_PELLETS;
    m_pSettings->m_nState = STATE_GAME_OVER;
    AddScheduledTask(TASK_NEXT_STATE, 2000);
}

// 0x2ec920: the maze in its other colours
void CGameLoop::ChangeCRAM()
{
    ClearFruitTask();
    m_pSettings->m_uPaint &= ~(PAINT_MAZE | PAINT_MAZE_AFTER_BLINK);
    m_pSettings->m_uPaint |= PAINT_BLINK_MAZE | PAINT_PUCKMAN;
    AddScheduledTask(TASK_NEXT_STATE, 200);
    m_pSettings->m_nState = m_pSettings->m_nState + 1;
}

// 0x2c51c4: and back in its own ones
void CGameLoop::RestoreCRAM()
{
    m_pSettings->m_uPaint &= ~(PAINT_MAZE | PAINT_BLINK_MAZE);
    m_pSettings->m_uPaint |= PAINT_MAZE_AFTER_BLINK | PAINT_PUCKMAN;
    AddScheduledTask(TASK_NEXT_STATE, 200);
    m_pSettings->m_nState = m_pSettings->m_nState + 1;
}

// no function of its own in the game
bool CGameLoop::IsLastStage()
{
    int stages = CProgressData::GetInstance()->m_nStages;
    return stages != -1 && m_pSettings->m_nLevel == stages - 1 && Scripts::m_nNextStage == 0;
}

// 0x4319c0 (PrepareNextLevelDataBeforeCutscene): the next stage, which can be chosen on the start page from now on
void CGameLoop::PrepareNextLevelData()
{
    if (m_pSettings->m_bStageWithoutDeath)
        m_pSettings->m_nStageRun = m_pSettings->m_nStageRun + 1;
    m_pSettings->m_bStageWithoutDeath = true;
    if (IsLastStage()) {
        m_pSettings->m_nState = m_pSettings->m_nState + 1;
        m_pSettings->m_nLivesLeft = m_pSettings->m_nLives - 1;
        CBridge::GetInstance()->SetGoToMenu(CBridge::GO_TO_GAME_WON);
        Scripts::OnGameWon(m_pSettings->m_nScore);
        return;
    }
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    m_pSettings->m_nLevel = Scripts::m_nNextStage != 0 ? Scripts::m_nNextStage - 1 : m_pSettings->m_nLevel + 1;     // new: a script can choose it
    Scripts::m_nNextStage = 0;
    unsigned short level = PacManTEWindow::EncodeValue((unsigned short)m_pSettings->m_nLevel);
    window->SetCurrentLevel(level);
    if (window->m_SaveData.m_uLastGameType < 3 && PacManTEWindow::DecodeValue(window->GetMaxUnlockedLevel()) < m_pSettings->m_nLevel)
        window->SetMaxUnlockedLevel(level);
    GamePage *page = (GamePage *)window->GetGameInstance()->GetPageFromHistory(GamePage::CD);
    if (page != nullptr && page->LoadMaze(m_pSettings->m_nLevel)) {
        page->PrepareMazeWidget();
        m_Maze.Init();
    }
    m_Layout.InitGameLayoutCommon();
    InitFruitDataForTheCurrentStage();
    m_Maze.InitPlayersLevelData();
    m_Maze.ClearVRAM();
    m_Maze.DrawGameLevel();
    m_Maze.InitPellets();
}

// ---------------------------------------------------------------- drawing

// 0x40b85c: at one of the stage's places for texts
void CGameLoop::DrawText(const char *frame, int place)
{
    CMaze::Point position = CMaze::GetPosition(CStageData::GetInstance()->m_Texts[place]);
    CMaze::Point middle = CMaze::WorldToScreenCoordinates(position.x, position.y);
    NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite = CBridge::GetInstance()->m_pObjects;
    int index = sprite->GetFrameByName(frame);
    CBridge *bridge = CBridge::GetInstance();
    if (Camera::IsNeeded()) {       // new: in the view, wherever its place in a large maze is
        int size = bridge->m_nTileSize;
        middle.x = std::max(bridge->m_nMazeX + size * 7, std::min(bridge->m_nMazeX + size * (Camera::COLUMNS - 7), middle.x));
        middle.y = std::max(bridge->m_nMazeY + size * 3, std::min(bridge->m_nMazeY + size * (Camera::ROWS - 3), middle.y));
    }
    sprite->PaintFrame(index, middle.x, middle.y - sprite->GetFrameHeight(index) / 2, 0);
}

// no function of its own in the game
int CGameLoop::GetDigitWidth(int frame)
{
    int width = CBridge::GetInstance()->m_pObjects->GetFrameWidth(frame);
    int wide = (int)((float)width * 1.1f);
    return width + 1 < wide ? wide : width + 1;
}

// 0x40a6b4, with DrawNumberImage (0x40a668): in white with its last digit there, or
// around that place: in blue, or in pink, where each digit is half its height above the next
void CGameLoop::DrawScore(int x, int y, int score, int digits)
{
    NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite = CBridge::GetInstance()->m_pObjects;
    static const char *const zeros[] = {"NUMBER_0", "NUMBER_0_BLUE", "NUMBER_0_PINK"};
    int zero = sprite->GetFrameByName(zeros[digits]);
    int width = GetDigitWidth(zero);
    int rise = digits == DIGITS_PINK ? sprite->GetFrameHeight(zero) / 2 : 0;
    int count = (int)std::to_string(score).length();
    if (digits != DIGITS_WHITE)
        x = x + count * width / 2 - width;
    if (digits == DIGITS_PINK)
        y = y + (sprite->GetFrameHeight(zero) + (count - 1) * (width / 2)) / 2;
    do {
        int digit = score % 10;
        if (digits == DIGITS_BLUE && digit == 1)     // narrower
            x = x + width - GetDigitWidth(zero + 1);
        sprite->PaintFrame(zero + digit, x, y, 0);
        x = x - width;
        y = y - rise;
        score = score / 10;
    } while (score != 0);
}

// 0x40bb18, but for tournaments
void CGameLoop::DrawCurrentScore()
{
    CBridge *bridge = CBridge::GetInstance();
    int right = bridge->m_nMazeX + bridge->m_nTileSize * 28 - GetDigitWidth(bridge->m_pObjects->GetFrameByName("NUMBER_0")) * 2;
    DrawScore(right, (bridge->m_AboveMaze.top + bridge->m_AboveMaze.bottom) / 2, m_pSettings->m_nScore, DIGITS_WHITE);
}

// 0x40b8f4: the best of this difficulty, or this game's once it is better, but not the demo's
void CGameLoop::DrawHighScore()
{
    CBridge *bridge = CBridge::GetInstance();
    int board = PacManTEWindow::GetInstance()->m_SaveData.m_uLastGameType;
    int best = board < LeaderboardSpecific::BOARDS ? (int)LeaderboardSpecific::m_pKernelModuleInst->GetHighScore(board) : 0;
    int y = (bridge->m_AboveMaze.top + bridge->m_AboveMaze.bottom) / 2;
    int frame = bridge->m_pObjects->GetFrameByName("HIGH_SCORE");
    bridge->m_pObjects->PaintFrame(frame, bridge->m_nMazeX, y, 0);
    int digit = GetDigitWidth(bridge->m_pObjects->GetFrameByName("NUMBER_0"));
    DrawScore(bridge->m_nMazeX + bridge->m_pObjects->GetFrameWidth(frame) + digit * 9, y, bridge->m_bDemo ? best : std::max(best, m_pSettings->m_nScore), DIGITS_WHITE);
}

// 0x409e24: from the right, those of the first stages up to this one, seven at the most
void CGameLoop::DrawFruitsList()
{
    CBridge *bridge = CBridge::GetInstance();
    int width = (int)((float)bridge->m_pFruits->GetFrameWidth(0) * 1.07f);
    int y = (bridge->m_BelowMaze.top + bridge->m_BelowMaze.bottom) / 2;
    int right = bridge->m_nMazeX + bridge->m_nTileSize * 27 - width / 2;
    for (int i = 0; i <= std::min(m_pSettings->m_nLevel, 6); i++) {
        const CProgressData::Fruit &fruit = CProgressData::GetInstance()->GetStage(i).m_Fruits[0];
        bridge->m_pFruits->PaintFrame(bridge->m_pFruits->GetFrameByName(fruit.m_sName.c_str()), right - i * width, y, 0);
    }
}

// 0x40b740: five at the most, without the one that is played
void CGameLoop::DrawLives()
{
    CBridge *bridge = CBridge::GetInstance();
    int frame = bridge->m_pObjects->GetFrameByName("PACMAN_LIFE");
    int y = (bridge->m_BelowMaze.top + bridge->m_BelowMaze.bottom) / 2 - bridge->m_pObjects->GetFrameHeight(frame) / 2;
    int lives = std::min(m_pSettings->m_nLives - 1, 5) + (m_pSettings->m_bShowAllLives ? 1 : 0);
    float width = (float)bridge->m_pObjects->GetFrameWidth(frame) * 1.2f;
    for (int i = 0; i < lives; i++)
        bridge->m_pObjects->PaintFrame(frame, bridge->m_nMazeX + bridge->m_nTileSize + (int)((float)i * width), y, 0);
}

// 0x40e4d4 (iPodDrawFillRect), in black
static void DrawFillRect(Renderer *renderer, int x, int y, int width, int height)
{
    renderer->PushColor();
    renderer->SetColor(Color(Color::BLACK));
    renderer->FillRect(x, y, width, height);
    renderer->PopColor();
}

// 0x40e700: the nest's door, the pellets, the characters and the texts, and black around the maze, which
// hides what leaves it by a tunnel; then the scores, the lives, the fruits and the controls
void CGameLoop::Paint(Renderer *renderer)
{
    CBridge *bridge = CBridge::GetInstance();
    bool wide = bridge->m_nHeight < bridge->m_nWidth;
    bool walls = !Effects::IsHidden(Effects::WALLS);
    int mazeWidth = bridge->m_nTileSize * 28;
    int mazeHeight = bridge->m_nTileSize * 31;
    int mazeBottom = bridge->m_nMazeY + mazeHeight;
    int controlsHeight = bridge->m_BottomControls.bottom - bridge->m_BottomControls.top;
    int bottom = bridge->m_nHeight - (wide ? 0 : controlsHeight);

    renderer->PushClipState();
    if (wide)
        renderer->SetClip(bridge->m_nMazeX - (bridge->m_nPlayWidth - mazeWidth) / 2, 0, bridge->m_nPlayWidth, bottom, false);
    else
        renderer->SetClip(0, 0, bridge->m_nWidth, bottom, false);
    unsigned int paint = m_pSettings->m_uPaint;
    if (!walls)
        DrawFillRect(renderer, bridge->m_nMazeX, bridge->m_nMazeY, mazeWidth, mazeHeight);
    if ((paint & PAINT_MAZE) != 0) {
        if (walls)
            m_Maze.DrawNestDoor(renderer, true, false);
        m_Maze.DrawPellets(renderer);
        m_Maze.DrawBonusFruits();
    } else if ((paint & PAINT_BLINK_MAZE) != 0) {
        m_Maze.DrawNestDoor(renderer, false, true);
    } else if ((paint & PAINT_MAZE_AFTER_BLINK) != 0) {
        m_Maze.DrawNestDoor(renderer, false, false);
    }
    if ((paint & PAINT_POWER_PELLETS) != 0)
        m_Maze.DrawPowerPellets(renderer);
    if (m_pSettings->m_bFruitShown && !Effects::IsHidden(Effects::FRUIT))
        m_Fruit.Draw();
    m_Fruit.DrawBurst(renderer);
    if ((paint & PAINT_FRUIT_SCORE) != 0)
        m_Fruit.DrawFruitScore();
    bool ghosts = (paint & (PAINT_GHOSTS | PAINT_PLAYER)) == PAINT_GHOSTS;
    if (ghosts)
        m_Maze.DrawGhosts(true);
    if ((paint & (PAINT_PUCKMAN | PAINT_PLAYER)) == PAINT_PUCKMAN)
        m_pSettings->m_Puckman.Draw();
    if (ghosts)
        m_Maze.DrawGhosts(false);
    int waits = bridge->m_nResumeTime;
    if ((paint & PAINT_READY) != 0 || (0 < waits && waits / 250 % 2 == 0))
        DrawText("READY", 1);
    if ((paint & PAINT_PLAYER) != 0)
        DrawText("PLAYER_ONE", 2);
    if ((paint & PAINT_GAME_OVER) != 0)
        DrawText("GAME_OVER", 1);
    int side = wide ? bridge->m_nMazeX : (bridge->m_nWidth - mazeWidth - 2) / 2;
    int right = wide ? bridge->m_nMazeX + mazeWidth : bridge->m_nWidth - side;
    if (0 < side) {
        DrawFillRect(renderer, 0, bridge->m_nMazeY, side, mazeHeight);
        DrawFillRect(renderer, right, bridge->m_nMazeY, side, mazeHeight);
    }
    DrawFillRect(renderer, 0, 0, bridge->m_nWidth, bridge->m_nMazeY);
    DrawFillRect(renderer, 0, mazeBottom, bridge->m_nWidth, bottom - mazeBottom);
    Scripts::OnDraw(false);
    Effects::Paint(renderer);
    renderer->PopClipState();
    bool scores = !Effects::IsHidden(Effects::SCORE);
    if ((paint & PAINT_LIVES) != 0 && !Effects::IsHidden(Effects::LIVES))
        DrawLives();
    if ((paint & PAINT_ROUND) != 0 && !Effects::IsHidden(Effects::STAGES))
        DrawFruitsList();
    if ((paint & PAINT_HIGH_SCORE) != 0 && scores)
        DrawHighScore();
    if ((paint & PAINT_SCORE) != 0 && scores)
        DrawCurrentScore();
    m_Layout.DrawController(renderer);
    m_Layout.DrawMenuButton();
    m_Layout.DrawStageNumber();
    Scripts::OnDraw(true);
}
