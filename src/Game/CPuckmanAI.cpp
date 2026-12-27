// CPuckmanAI, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CPuckmanAI.h"
#include "Game/Achievements.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/PacManTEWindow.h"
#include "Game/SoundLoader.h"
#include "Mods/Effects.h"
#include "Mods/ModFolder.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/System/Importers/Momonga.h"

// a pellet is heard for 20 frames. (The game counts the frames of the device; here it is always as at 60 a second.)
enum { EAT_TIME = 20 * 1000 / 60, SHORT_EAT_TIME = 300, EAT_DISTANCE = 11 };
enum { FRAME_TIME = 25, DEATH_WAIT_TIME = 960, DEATH_FRAME_TIME = 100, DEATH_FRAMES = 11 };

// 0x2c7bf4
CPuckmanAI::CPuckmanAI() : m_pMaze(nullptr)
{
    ResetState();
}

// 0x2c7a08
void CPuckmanAI::ResetState()
{
    m_nDirection = CStageData::DIRECTION_LEFT;
    m_nX = m_nY = m_nTileX = m_nTileY = m_nIndex = m_nStepX = m_nStepY = 0;
    m_bPower = m_bStopped = false;
    m_uSpeeds[SPEED_NORMAL] = m_uSpeeds[SPEED_POWER] = m_uSpeeds[SPEED_FAST] = 0;
    m_nEatenBefore = 0;
    m_nDelay = 0;
    m_bDead = false;
    m_eDeath = DEATH_WAITS;
    m_nDeathTime = DEATH_WAIT_TIME;
    m_nDeathFrame = 0;
    m_nFrameTime = FRAME_TIME;
    m_uKeys = 0;
    m_nFrame = 0;
    m_nEatTime = 0;
    m_nEatDistance = 0;
}

// 0x2c7bf8: at the stage's place for her, going the stage's way
void CPuckmanAI::InitState()
{
    CStageData *stage = CStageData::GetInstance();
    CMaze::Point place = CMaze::GetPosition(stage->m_Pacman);
    m_nX = place.x;
    m_nY = place.y;
    m_nFrameTime = FRAME_TIME;
    UpdateTile();
    SetDirection(stage->m_nPacmanDirection);
    CBridge::GetInstance()->ClearDirectionKeys();
}

// no function of its own in the game
void CPuckmanAI::SetDirection(int direction)
{
    m_nDirection = direction;
    CMaze::Point step = CMaze::GetStep(direction);
    m_nStepX = step.x;
    m_nStepY = step.y;
}

// no function of its own in the game
void CPuckmanAI::UpdateTile()
{
    CMaze::Point tile = CMaze::Pos2TilePos(m_nX, m_nY);
    m_nTileX = tile.x;
    m_nTileY = tile.y;
    m_nIndex = CMaze::TilePos2VRAM(tile.x, tile.y);
}

// new: to the middle of another cell of the maze. False when she cannot be there.
bool CPuckmanAI::PlaceAt(int tileX, int tileY)
{
    if (m_bDead || m_pMaze->IsThisTileAWall(tileX, tileY))
        return false;
    m_nX = tileX * 8 + 4;
    m_nY = tileY * 8 + 4;
    UpdateTile();
    return true;
}

// 0x2ccc90: the keys, and her mouth: moving, or half open at a wall
void CPuckmanAI::RunSingleFrame(int ticks)
{
    if (m_bDead) {
        RunDeadStates(ticks);
        return;
    }
    m_uKeys = CBridge::GetInstance()->m_uKeys;
    if (m_bStopped) {
        m_nFrame = m_nDirection == CStageData::DIRECTION_RIGHT || m_nDirection == CStageData::DIRECTION_UP ? 3 : 0;
        return;
    }
    m_nFrameTime = m_nFrameTime - ticks;
    if (m_nFrameTime < 0) {
        m_nFrame = (m_nFrame + 1) % 4;
        m_nFrameTime = FRAME_TIME;
    }
}

// 0x2cca18: at the end a life is lost, and the game goes to the next state
void CPuckmanAI::RunDeadStates(int ticks)
{
    m_nDeathTime = m_nDeathTime - ticks;
    if (0 < m_nDeathTime)
        return;
    CGameSettings *settings = m_pMaze->m_pSettings;
    switch (m_eDeath) {
    case DEATH_WAITS:
        m_eDeath = DEATH_TURNS;
        m_nDeathFrame = 0;
        m_nDeathTime = DEATH_FRAME_TIME;
        m_nFrame = 1;
        CBridge::GetInstance()->m_pGameLoop->ClearFruitTask();
        SoundLoader::GetInstance()->PlaySound(SoundLoader::SOUND_DIE);
        m_nDirection = CStageData::DIRECTION_DOWN;
        break;
    case DEATH_TURNS:
        m_nDeathTime = DEATH_FRAME_TIME;
        m_nFrame = (m_nFrame + 1) % 4;
        m_nDeathFrame = m_nDeathFrame + 1;
        if (m_nDeathFrame == DEATH_FRAMES) {
            m_nFrame = 0;
            m_eDeath = DEATH_OVER;
        }
        break;
    case DEATH_OVER:
        settings->m_nLives = settings->m_nLives - 1;
        settings->m_bStageWithoutDeath = false;
        PacManTEWindow::GetInstance()->m_SaveData.m_uLivesLost++;
        settings->m_nState = CGameLoop::STATE_DEAD;
        Scripts::OnLifeLost(settings->m_nLives);
        break;
    }
}

// 0x2c7d70, with MoveDemoMiddle (0x32c6dc): away from Pinky, or after it while Blinky is blue. The way is only picked in the
// middle of a cell.
void CPuckmanAI::MoveInDemoState()
{
    if ((m_nX & 7) != 4 || (m_nY & 7) != 4 || CMaze::CheckWrapAround(m_nTileX, m_nTileY) != 0)
        return;
    const CGhostAI *ghosts = m_pMaze->m_pSettings->m_pGhosts;
    CMaze::Point target = ghosts[CGhostAI::PINKY].m_Next;
    if (!ghosts[CGhostAI::BLINKY].m_bPanic)
        target = { m_nTileX * 2 - target.x, m_nTileY * 2 - target.y };
    SetDirection(m_pMaze->CalcPath({ m_nTileX, m_nTileY }, m_nDirection, target, false, nullptr));
}

// 0x32c7b4: an eighth of a cell further, if it is time. She can turn before she is in the middle of a crossing: then she
// moves both ways at once until she is in the middle of the new road. In a tunnel she can only turn round.
void CPuckmanAI::RunSingleMove()
{
    if (0 <= m_nDelay) {
        m_nDelay = m_nDelay - 1;
        return;
    }
    if (m_nDelay != -1)
        m_nDelay = m_nDelay + 1;
    int speed = m_nDelay < -1 ? SPEED_FAST : m_bPower ? SPEED_POWER : SPEED_NORMAL;
    if ((m_pMaze->m_pSettings->m_uStepBit & m_uSpeeds[speed]) == 0)
        return;
    m_nEatenBefore = m_pMaze->m_pSettings->m_nPelletsEaten;

    int tunnel = CMaze::CheckWrapAround(m_nTileX, m_nTileY);
    int next = m_nDirection;
    for (int direction = 0; direction < 4; direction++) {
        if (m_uKeys == CBridge::DIRECTION_KEYS[direction])
            next = direction;
    }
    m_bStopped = false;
    if (CBridge::GetInstance()->m_bDemo) {
        MoveInDemoState();
    } else if (tunnel != 0) {
        bool sideways = next == CStageData::DIRECTION_LEFT || next == CStageData::DIRECTION_RIGHT;
        if ((tunnel & (sideways ? CMaze::WRAP_Y : CMaze::WRAP_X)) == 0)
            SetDirection(next);
    } else if (!m_pMaze->IsWallBeside(m_nIndex, next)) {
        SetDirection(next);
    } else if (m_pMaze->IsWallBeside(m_nIndex, m_nDirection) && ((m_nStepX != 0 ? m_nX : m_nY) & 7) == 4) {
        m_bStopped = true;
        return;
    }

    m_nEatDistance = m_nEatDistance + 1;
    if (m_bStopped)
        m_nEatTime = m_nEatTime < SHORT_EAT_TIME ? m_nEatTime : (int)SHORT_EAT_TIME;
    m_nX = (m_nX + m_nStepX + CMaze::GetWidth()) % CMaze::GetWidth();
    m_nY = (m_nY + m_nStepY + CMaze::GetHeight()) % CMaze::GetHeight();
    UpdateTile();
    if (tunnel != 0)
        return;
    int &across = m_nStepX != 0 ? m_nY : m_nX;
    if ((across & 7) < 4)
        across = across + 1;
    else if (4 < (across & 7))
        across = across - 1;
    CheckForEatedItems();
}

// 0x2cb8f4, in every step: the sound of eating ends when she did not eat for a while, or went on without. The siren is back
// then, unless a monster is blue or on its way home.
void CPuckmanAI::UpdateEatCycle()
{
    SoundLoader *sounds = SoundLoader::GetInstance();
    m_nEatTime = m_nEatTime - 1000 / 60;
    if (0 <= m_nEatTime) {
        if (EAT_DISTANCE <= m_nEatDistance)
            sounds->StopEating();
        return;
    }
    m_nEatTime = EAT_TIME;
    sounds->StopEating();
    bool eyes = sounds->IsSoundPlaying(SoundLoader::SOUND_EYES);
    bool power = sounds->IsSoundPlaying(SoundLoader::SOUND_POWER);
    if (eyes && power)
        sounds->StopSound(SoundLoader::SOUND_POWER);
    if (eyes || power)
        m_pMaze->StopSirens();
    else
        m_pMaze->PlaySiren();
}

// 0x32c0a0: the fruit, and the pellets
void CPuckmanAI::CheckForEatedItems()
{
    CGameSettings *settings = m_pMaze->m_pSettings;
    CGameLoop *loop = CBridge::GetInstance()->m_pGameLoop;
    SoundLoader *sounds = SoundLoader::GetInstance();
    if (settings->m_bFruitShown && settings->m_pFruit->m_Tile.x == m_nTileX && settings->m_pFruit->m_Tile.y == m_nTileY) {
        PacManTEWindow::GetInstance()->m_SaveData.m_uFruitCount++;
        if (settings->m_bFruitEaten)
            settings->m_nFruitRun = settings->m_nFruitRun + 1;
        settings->m_bFruitEaten = true;
        settings->m_nFruitScore = Scripts::OnFruitEaten(settings->m_nFruitScore);
        m_pMaze->UpdateScore(settings->m_nFruitScore);
        settings->m_pFruit->Remove();
        Achievements::m_pKernelModuleInst->OnEatFruit(settings->m_nFruitFrame);
        settings->m_uPaint |= CGameLoop::PAINT_FRUIT_SCORE;
        loop->AddScheduledTask(CGameLoop::TASK_HIDE_FRUIT_SCORE, 2000);
        sounds->PlaySound(SoundLoader::SOUND_FRUIT);
    }
    if (-2 < m_nDelay)
        m_nDelay = -1;
    unsigned char &tile = settings->m_Vram[m_nIndex];
    const CProgressData::Pellet *pellet = CProgressData::GetInstance()->GetPellet(tile);
    if (pellet == nullptr)
        return;
    if (tile == CProgressData::TILE_POWER_PELLET)
        m_pMaze->StartPower();
    unsigned char eaten = tile;
    tile = CProgressData::TILE_ROAD;
    settings->m_nPelletsEaten = settings->m_nPelletsEaten + 1;
    m_pMaze->UpdateScore(Scripts::OnDot(m_nIndex, eaten, pellet->m_nScore));
    m_pMaze->CheckGhostsExitHomeCounters();
    m_nDelay = pellet->m_nDelay;
    sounds->Eat(eaten == CProgressData::TILE_FAT_PELLET && ModFolder::IsInUse());      // the game has one sound for all
    m_nEatTime = m_bStopped ? SHORT_EAT_TIME : EAT_TIME;
    m_nEatDistance = 0;
}

// 0x40c9e8: not in the last cells of a tunnel
void CPuckmanAI::Draw()
{
    static const char *const frames[] = {"PAC_RIGHT_1", "PAC_DOWN_1", "PAC_LEFT_1", "PAC_UP_1"};
    CGameSettings *settings = m_pMaze->m_pSettings;
    if (settings->m_nKillPhase != 0 || m_eDeath == DEATH_OVER)
        return;
    if (Effects::IsHidden(Effects::PLAYER) || m_nX < 10 || CMaze::GetWidth() - 10 <= m_nX)
        return;
    if (settings->m_nPelletsEaten == settings->m_nPellets)
        m_nFrame = 0;
    CMaze::Point place = CMaze::WorldToScreenCoordinates(m_nX, m_nY);
    if (m_eDeath == DEATH_WAITS && Effects::DrawDisguise(Effects::PLAYER, m_nDirection, m_nFrame, place.x, place.y))
        return;
    NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite = CBridge::GetInstance()->m_pObjects;
    sprite->PaintFrame(sprite->GetFrameByName(m_eDeath == DEATH_TURNS ? "PAC_DIE_1" : frames[m_nDirection]) + m_nFrame, place.x, place.y, 0);
}
