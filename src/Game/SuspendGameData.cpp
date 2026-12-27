// SuspendGameData: each part of a game written to the saved state and read from it, from libfmk.so (arm64). Addresses are Ghidra's
// (image base 0x100000). In the game these functions are with their classes.
#include "Game/SuspendGameData.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/PacManTEWindow.h"
#include <cstdlib>
#include <cstring>

// the way a number is encoded: its bits turned by three. (0x2c1fbc and those after it, one for each type)
template <class T> static T Encode(T value)
{
    return (T)(value >> 3 | value << (sizeof(T) * 8 - 3));
}

template <class T> static T Decode(T value)
{
    return (T)(value << 3 | value >> (sizeof(T) * 8 - 3));
}

// no functions of their own in the game
static void StorePoint(int *to, const CMaze::Point &from)
{
    to[0] = from.x;
    to[1] = from.y;
}

static CMaze::Point GetPoint(const int *from)
{
    return { from[0], from[1] };
}

// 0x2c7e50
void CPuckmanAI::SuspendGamePuckmanAI(PuckmanAISuspendGameData *data)
{
    int next = m_nDirection;
    for (int direction = 0; direction < 4; direction++) {
        if (m_uKeys == CBridge::DIRECTION_KEYS[direction])
            next = direction;
    }
    CMaze::Point place = CMaze::GetPosition(CStageData::GetInstance()->m_Pacman);
    CMaze::Point start = CMaze::Pos2TilePos(place.x, place.y);
    CMaze::Point step = CMaze::GetStep(next);
    data->m_nDirection = (signed char)m_nDirection;
    data->m_nX = m_nX;
    data->m_nY = m_nY;
    data->m_nTileX = m_nTileX;
    data->m_nTileY = m_nTileY;
    data->m_nStepX = m_nStepX;
    data->m_nStepY = m_nStepY;
    data->m_nDemoTileX = start.x;
    data->m_nDemoTileY = start.y;
    data->m_nNextStepX = step.x;
    data->m_nNextStepY = step.y;
    data->m_nNextDirection = (signed char)next;
    data->m_bPower = m_bPower;
    data->m_bStopped = m_bStopped;
    for (int i = 0; i < 3; i++)
        data->m_uSpeeds[i] = m_uSpeeds[i];
    data->m_nDelay = m_nDelay;
    data->m_nEatenBefore = m_nEatenBefore;
    data->m_eDeath = m_eDeath;
    data->m_nDeathTime = m_nDeathTime;
    data->m_uKeys = m_uKeys;
    data->m_bDead = m_bDead;
    data->m_nFrame = (signed char)m_nFrame;
    data->m_nIndex = (short)m_nIndex;
    data->m_nNeighbors[CStageData::DIRECTION_RIGHT] = (short)(m_nIndex - CGameSettings::MAP_ROWS);
    data->m_nNeighbors[CStageData::DIRECTION_DOWN] = (short)(m_nIndex + 1);
    data->m_nNeighbors[CStageData::DIRECTION_LEFT] = (short)(m_nIndex + CGameSettings::MAP_ROWS);
    data->m_nNeighbors[CStageData::DIRECTION_UP] = (short)(m_nIndex - 1);
    data->m_nSum = GetSuspendDataSum(*data);
}

// 0x2c7fa8. How many of her pictures are over when she dies is not saved, so they begin again.
bool CPuckmanAI::ResumeGamePuckmanAI(const PuckmanAISuspendGameData *data)
{
    m_nDirection = data->m_nDirection & 3;
    m_nX = data->m_nX;
    m_nY = data->m_nY;
    m_nTileX = data->m_nTileX;
    m_nTileY = data->m_nTileY;
    m_nIndex = CMaze::TilePos2VRAM(m_nTileX, m_nTileY);
    m_nStepX = data->m_nStepX;
    m_nStepY = data->m_nStepY;
    m_bPower = data->m_bPower;
    m_bStopped = data->m_bStopped;
    for (int i = 0; i < 3; i++)
        m_uSpeeds[i] = data->m_uSpeeds[i];
    m_nDelay = data->m_nDelay;
    m_nEatenBefore = data->m_nEatenBefore;
    m_eDeath = data->m_eDeath;
    m_nDeathTime = data->m_nDeathTime;
    m_nDeathFrame = 0;
    m_uKeys = data->m_uKeys;
    m_bDead = data->m_bDead;
    m_nFrame = data->m_nFrame & 3;
    return data->m_nSum == GetSuspendDataSum(*data);
}

// 0x2c3f28
void CFruitAI::SuspendGameFruitAI(FruitAISuspendGameData *data)
{
    data->m_nGhost = 2;     // the game's number for it
    data->m_nX = m_nX;
    data->m_nY = m_nY;
    StorePoint(data->m_nNext, m_Next);
    StorePoint(data->m_nStep, m_Step);
    StorePoint(data->m_nNextStep, m_NextStep);
    StorePoint(data->m_nTile, m_Tile);
    data->m_nBounce = m_nBounce;
    data->m_nDirection = (signed char)m_nDirection;
    data->m_nNextDirection = (signed char)m_nNextDirection;
    data->m_eDead = m_eDead;
    data->m_bPanic = m_bPanic;
    data->m_bTurnRound = m_bTurnRound;
    data->m_nWaypoint = (signed char)m_nWaypoint;
    data->m_nBounceTime = m_nBounceTime;
    for (int i = 0; i < 4; i++) {
        data->m_Waypoints[i][0] = (signed char)m_Waypoints[i].x;
        data->m_Waypoints[i][1] = (signed char)m_Waypoints[i].y;
    }
    data->m_nSum = GetSuspendDataSum(*data);
}

// 0x2c401c
bool CFruitAI::ResumeGameFruitAI(const FruitAISuspendGameData *data)
{
    m_nX = data->m_nX;
    m_nY = data->m_nY;
    m_Next = GetPoint(data->m_nNext);
    m_Step = GetPoint(data->m_nStep);
    m_NextStep = GetPoint(data->m_nNextStep);
    m_Tile = GetPoint(data->m_nTile);
    m_nBounce = data->m_nBounce & 1;
    m_nDirection = data->m_nDirection & 3;
    m_nNextDirection = data->m_nNextDirection & 3;
    m_eDead = data->m_eDead;
    m_bPanic = data->m_bPanic;
    m_bTurnRound = data->m_bTurnRound;
    m_nWaypoint = data->m_nWaypoint & 3;
    m_nBounceTime = data->m_nBounceTime;
    for (int i = 0; i < 4; i++)
        m_Waypoints[i] = { data->m_Waypoints[i][0], data->m_Waypoints[i][1] };
    return data->m_nSum == GetSuspendDataSum(*data);
}

// 0x2c7748. Only Blinky has the speeds for when few pellets are left in the game.
void CGhostAI::SuspendGameGhostAI(GhostAISuspendGameData *data)
{
    enum { BLUE = 0x11, NOT_BLUE_YET = 0 };
    data->m_nGhost = m_nGhost;
    data->m_nX = m_nX;
    data->m_nY = m_nY;
    StorePoint(data->m_nNext, m_Next);
    StorePoint(data->m_nStep, m_Step);
    StorePoint(data->m_nNextStep, m_NextStep);
    StorePoint(data->m_nTile, m_Tile);
    data->m_n34 = 4;
    data->m_nDirection = (signed char)m_nDirection;
    data->m_nNextDirection = (signed char)m_nNextDirection;
    for (int i = 0; i < SPEEDS; i++)
        data->m_uSpeeds[i] = m_nGhost == BLINKY || i < SPEED_ANGRY ? m_uSpeeds[i] : 0;
    data->m_nColors = m_bPanic ? BLUE : NOT_BLUE_YET;
    data->m_eDead = m_eDead;
    data->m_eHome = m_eHome;
    data->m_bPanic = m_bPanic;
    data->m_bTurnRound = m_bTurnRound;
    memcpy(data->m_WaysTaken, m_WaysTaken, sizeof(data->m_WaysTaken));
    StorePoint(data->m_nRest, m_Rest);
    data->m_nSum = GetSuspendDataSum(*data);
}

// 0x2c7898
bool CGhostAI::ResumeGameGhostAI(const GhostAISuspendGameData *data)
{
    m_nX = data->m_nX;
    m_nY = data->m_nY;
    m_Next = GetPoint(data->m_nNext);
    m_Step = GetPoint(data->m_nStep);
    m_NextStep = GetPoint(data->m_nNextStep);
    m_Tile = GetPoint(data->m_nTile);
    m_nDirection = data->m_nDirection & 3;
    m_nNextDirection = data->m_nNextDirection & 3;
    for (int i = 0; i < SPEEDS; i++)
        m_uSpeeds[i] = data->m_uSpeeds[i];
    m_eDead = data->m_eDead;
    m_eHome = data->m_eHome;
    m_bPanic = data->m_bPanic;
    m_bTurnRound = data->m_bTurnRound;
    memcpy(m_WaysTaken, data->m_WaysTaken, sizeof(data->m_WaysTaken));
    m_Rest = GetPoint(data->m_nRest);
    return data->m_nSum == GetSuspendDataSum(*data);
}

// 0x2c674c
void CMaze::SuspendGameMaze(MazeSuspendGameData *data)
{
    data->m_n00 = 750;
    data->m_bPowerPelletsShown = m_bPowerPelletsShown;
    data->m_nSiren = m_nSiren;
    data->m_nSirenStep = m_nSirenStep;
    data->m_nNextSiren = m_nNextSiren;
    data->m_nSum = GetSuspendDataSum(*data);
}

// 0x2c67bc
bool CMaze::ResumeGameMaze(const MazeSuspendGameData *data)
{
    m_bPowerPelletsShown = data->m_bPowerPelletsShown;
    m_nSiren = data->m_nSiren;
    m_nSirenStep = data->m_nSirenStep;
    m_nNextSiren = data->m_nNextSiren;
    return data->m_nSum == GetSuspendDataSum(*data);
}

// 0x2c6888, with a part of StoreSuspendGameData: what is about to begin begins at once when the game goes on. (The second
// structure of the game's function is for stages with a time limit, which only the bought mazes have.)
void CGameSettings::SuspendGameGameSettings(GameSettingsSuspendGameData *data)
{
    const CProgressData::Stage &stage = CProgressData::GetInstance()->GetStage(m_nLevel);
    data->m_uFactoredScore = Encode((unsigned int)m_nScore);
    data->m_uScore = Encode((unsigned int)m_nScore);
    data->m_uGhostRun = Encode((unsigned int)m_nGhostRun);
    data->m_uFruitRun = Encode((unsigned int)m_nFruitRun);
    data->m_bFruitEaten = m_bFruitEaten;
    data->m_uStageRun = Encode((unsigned int)m_nStageRun);
    data->m_bStageWithoutDeath = m_bStageWithoutDeath;
    data->m_uLivesLeft = Encode((unsigned int)m_nLivesLeft);
    data->m_uLevel = Encode((unsigned short)m_nLevel);
    data->m_uLives = Encode((unsigned char)m_nLives);
    data->m_nState = (unsigned char)m_nState;
    int tasks = 0;
    for (const TTask &task : m_Tasks) {
        if (tasks == GameSettingsSuspendGameData::MOST_TASKS)
            break;
        bool atOnce = task.m_nTask == CGameLoop::TASK_NEXT_STATE || task.m_nTask == CGameLoop::TASK_HIDE_READY;
        data->m_Tasks[tasks].m_nTask = (unsigned char)task.m_nTask;
        data->m_Tasks[tasks].m_nTime = atOnce ? 0 : task.m_nTime;
        tasks++;
    }
    data->m_nTasks = (unsigned char)tasks;
    data->m_uPaint = m_uPaint;
    memcpy(data->m_PlayerPellets, m_PlayerPellets, sizeof(data->m_PlayerPellets));
    memcpy(data->m_nChanges, m_nChanges, sizeof(m_nChanges));
    memcpy(data->m_Vram, m_Vram, sizeof(data->m_Vram));
    data->m_nChange = m_nChange;
    data->m_nChangeTime = m_nChangeTime;
    data->m_nGhostTime = m_nGhostTime;
    data->m_nGhostFrame = m_nGhostFrame;
    data->m_nBlinkTime = m_nBlinkTime;
    data->m_uStepBit = m_uStepBit;
    data->m_nStepTime = m_nStepTime;
    data->m_bFewPellets = m_bFewPellets;
    data->m_bFewestPellets = m_bFewestPellets;
    data->m_nFewPellets = stage.m_nFewPellets;
    data->m_nFewestPellets = stage.m_nFewestPellets;
    data->m_nLeaveAt[0] = m_nLeaveAt[CGhostAI::INKY];
    data->m_nLeaveAt[1] = m_nLeaveAt[CGhostAI::PINKY];
    data->m_nLeaveAt[2] = m_nLeaveAt[CGhostAI::CLYDE];
    data->m_nWaitTime = m_nWaitTime;
    data->m_nWaited = m_nWaited;
    data->m_nEatenAfterDeath = m_nEatenAfterDeath;
    data->m_nPowerSteps = m_nPowerSteps;
    data->m_nPowerLeft = m_nPowerLeft;
    data->m_bFruitShown = m_bFruitShown;
    data->m_nFruit = (unsigned char)m_nFruit;
    data->m_nFruitFrame = m_nFruitFrame;
    data->m_nFruitScore = m_nFruitScore;
    data->m_uFruitsShown = m_uFruitsShown;
    data->m_nKiller = m_nKiller;
    data->m_nGhostsEaten = m_nGhostsEaten;
    data->m_nCaught = m_nCaught;
    data->m_nKillPhase = m_nKillPhase;
    data->m_nExtraLives = (short)m_nExtraLives;
    data->m_nPelletsEaten = m_nPelletsEaten;
    for (int i = 0; i < 3; i++)
        data->m_nEatenFor[i] = m_nEatenFor[CGhostAI::PINKY + i];
    data->m_bAfterDeath = m_bAfterDeath;
    data->m_n9f8 = 750;
    data->m_b9fc = true;
    data->m_bShowAllLives = m_bShowAllLives;
    data->m_nPellets = m_nPellets;
    data->m_ba0c = true;
    data->m_nSum = GetSuspendDataSum(*data);
}

// 0x2c6b74
bool CGameSettings::ResumeGameGameSettings(const GameSettingsSuspendGameData *data)
{
    m_nScore = (int)Decode(data->m_uScore);
    m_nGhostRun = (int)Decode(data->m_uGhostRun);
    m_nFruitRun = (int)Decode(data->m_uFruitRun);
    m_bFruitEaten = data->m_bFruitEaten;
    m_nStageRun = (int)Decode(data->m_uStageRun);
    m_bStageWithoutDeath = data->m_bStageWithoutDeath;
    m_nLivesLeft = (int)Decode(data->m_uLivesLeft);
    m_nLevel = Decode(data->m_uLevel);
    m_nLives = (signed char)Decode(data->m_uLives);
    m_nState = data->m_nState;
    m_Tasks.clear();
    for (int i = 0; i < data->m_nTasks && i < GameSettingsSuspendGameData::MOST_TASKS; i++)
        m_Tasks.push_back({ data->m_Tasks[i].m_nTask, data->m_Tasks[i].m_nTime });
    m_uPaint = data->m_uPaint;
    memcpy(m_PlayerPellets, data->m_PlayerPellets, sizeof(data->m_PlayerPellets));
    memcpy(m_nChanges, data->m_nChanges, sizeof(m_nChanges));
    memcpy(m_Vram, data->m_Vram, sizeof(data->m_Vram));
    m_nChange = data->m_nChange;
    m_nChangeTime = data->m_nChangeTime;
    m_nGhostTime = data->m_nGhostTime;
    m_nGhostFrame = data->m_nGhostFrame & 1;
    m_nBlinkTime = data->m_nBlinkTime;
    m_uStepBit = data->m_uStepBit;
    m_nStepTime = data->m_nStepTime;
    m_bFewPellets = data->m_bFewPellets;
    m_bFewestPellets = data->m_bFewestPellets;
    m_nLeaveAt[CGhostAI::BLINKY] = 0;
    m_nLeaveAt[CGhostAI::INKY] = data->m_nLeaveAt[0];
    m_nLeaveAt[CGhostAI::PINKY] = data->m_nLeaveAt[1];
    m_nLeaveAt[CGhostAI::CLYDE] = data->m_nLeaveAt[2];
    m_nWaitTime = data->m_nWaitTime;
    m_nWaited = data->m_nWaited;
    m_nEatenAfterDeath = data->m_nEatenAfterDeath;
    m_nPowerSteps = data->m_nPowerSteps;
    m_nPowerLeft = data->m_nPowerLeft;
    m_bFruitShown = data->m_bFruitShown;
    m_nFruit = data->m_nFruit;
    m_nFruitFrame = data->m_nFruitFrame;
    m_nFruitScore = data->m_nFruitScore;
    m_uFruitsShown = data->m_uFruitsShown;
    m_nKiller = data->m_nKiller;
    m_nGhostsEaten = data->m_nGhostsEaten;
    m_nCaught = data->m_nCaught;
    m_nKillPhase = data->m_nKillPhase;
    m_nExtraLives = data->m_nExtraLives;
    m_nPelletsEaten = data->m_nPelletsEaten;
    m_nEatenFor[CGhostAI::BLINKY] = 0;
    for (int i = 0; i < 3; i++)
        m_nEatenFor[CGhostAI::PINKY + i] = data->m_nEatenFor[i];
    m_bAfterDeath = data->m_bAfterDeath;
    m_bShowAllLives = data->m_bShowAllLives;
    m_nPellets = data->m_nPellets;
    return data->m_nSum == GetSuspendDataSum(*data);
}

// 0x2dab0c (PacManTEWindow::StoreSuspendGameData): not before the game's first stage is made ready, as InitPlayerLevelData tells
// it in the game
void CBridge::StoreGame()
{
    if (!m_bGame)
        return;
    GameSaveStruct &save = PacManTEWindow::GetInstance()->m_SaveData;
    save.m_bSuspendedGameIsOK = m_Settings.m_nState != CGameLoop::STATE_NEW_GAME;
    if (!save.m_bSuspendedGameIsOK)
        return;
    SuspendedGame data;
    memset((void *)&data, 0, sizeof(data));      // what is between the members, too
    data.m_nContinues = (unsigned char)m_nContinues;
    data.m_bStarted = true;
    m_Settings.m_Puckman.SuspendGamePuckmanAI(&data.m_Puckman);
    m_pGameLoop->m_Fruit.SuspendGameFruitAI(&data.m_Fruit);
    for (int i = 0; i < CGhostAI::COUNT; i++)
        m_pGameLoop->m_Ghosts[i].SuspendGameGhostAI(&data.m_Ghosts[i]);
    m_pGameLoop->m_Maze.SuspendGameMaze(&data.m_Maze);
    m_Settings.SuspendGameGameSettings(&data.m_Settings);
    data.m_nSum = GetSuspendDataSum(data);
    static_assert(sizeof(save.m_SuspendedGame) == sizeof(data), "GameSaveStruct has the wrong size for a game");
    memcpy(save.m_SuspendedGame, &data, sizeof(data));
    save.m_u1ee0 = 0;       // the ones for stages with a time limit
    save.m_n1ee4 = 0;
    save.m_n1ee8 = -1;
    save.m_u1eec = 0;
    save.m_n1ef0 = 0;
    save.m_n1ef4 = 0;
}

// no function of its own in the game, which takes any game that is there: whether it can be gone on with; then its stage is the
// current one
bool CBridge::CheckStoredGame()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    SuspendedGame data;
    memcpy((void *)&data, window->m_SaveData.m_SuspendedGame, sizeof(data));
    const GameSettingsSuspendGameData &settings = data.m_Settings;
    int level = Decode(settings.m_uLevel);
    if (!window->m_SaveData.m_bSuspendedGameIsOK || 2 < window->m_SaveData.m_uLastGameType || data.m_nSum != GetSuspendDataSum(data) ||
        GameSettingsSuspendGameData::MOST_TASKS < settings.m_nTasks || 255 < level || (unsigned int)settings.m_nKiller > CGhostAI::COUNT ||
        (unsigned int)settings.m_nCaught > CGhostAI::COUNT || (unsigned int)settings.m_nGhostsEaten > CGhostAI::COUNT ||
        (unsigned int)data.m_Maze.m_nSiren > 4)
        return false;
    window->SetCurrentLevel(PacManTEWindow::EncodeValue((unsigned short)level));
    return true;
}

// 0x2cb08c (PacManTEWindow::RestoreSuspendGameData): after FromMenuStartGame, which made the maze ready
void CBridge::RestoreGame()
{
    SuspendedGame data;
    memcpy((void *)&data, PacManTEWindow::GetInstance()->m_SaveData.m_SuspendedGame, sizeof(data));
    m_Settings.ResumeGameGameSettings(&data.m_Settings);
    m_Settings.m_Puckman.m_pMaze = &m_pGameLoop->m_Maze;
    m_Settings.m_Puckman.ResumeGamePuckmanAI(&data.m_Puckman);
    m_pGameLoop->m_Fruit.ResumeGameFruitAI(&data.m_Fruit);
    for (int i = 0; i < CGhostAI::COUNT; i++)
        m_pGameLoop->m_Ghosts[i].ResumeGameGhostAI(&data.m_Ghosts[i]);
    m_pGameLoop->m_Maze.ResumeGameMaze(&data.m_Maze);
    m_nContinues = data.m_nContinues;
    ClearDirectionKeys();
}
