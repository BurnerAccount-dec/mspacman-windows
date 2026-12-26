// CCoffeebreakLoop, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CCoffeebreakLoop.h"
#include "Game/CBridge.h"
#include "Game/PacManTEWindow.h"
#include "Game/SoundLoader.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include <algorithm>
#include <cstdlib>

using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Color;

// the scenes' times are in fifteenths of a millisecond
enum { TIME_SCALE = 15 };

enum { MUSIC_STEP = 2 };

static const int SCENE_SOUNDS[] = {SoundLoader::SOUND_THEY_MEET, SoundLoader::SOUND_THE_CHASE, SoundLoader::SOUND_JUNIOR};

// 0x2c3b6c
CCoffeebreakLoop::CCoffeebreakLoop()
    : m_bPlaying(false), m_nScene(0), m_nStep(0), m_nStepTime(0), m_nEndTime(0), m_nImageTime(0), m_nImage(0), m_nSize(0), m_Actors()
{
}

// 0x2fce80. The music waits for the board, because the next maze is made ready after this, which pauses every sound.
void CCoffeebreakLoop::Init(int scene)
{
    m_bPlaying = true;
    m_nScene = scene;
    m_nStep = 0;
    m_nStepTime = 0;
    m_nImageTime = 0;
    m_nImage = 0;
    m_nEndTime = 1000;
    for (Actor &actor : m_Actors)
        actor = Actor();
    InitScene();
    InitStep();
    SoundLoader::GetInstance()->StopAllSounds();
}

// 0x2b411c (handleMenuBack): back ends it
void CCoffeebreakLoop::Skip()
{
    m_nStep = (int)m_Steps.size();
    m_nEndTime = 0;
}

// no function of its own in the game
int CCoffeebreakLoop::GetSpeed(int time, int distance)
{
    return distance == 0 ? 0 : time / distance;
}

// parts of 0x2fb190: a board with the scene's number and its name. It claps shut and opens again.
void CCoffeebreakLoop::AddClapboard(const char *number, const char *text, int left, int top)
{
    const struct { int m_nTime; const char *m_szImage; } claps[] = {
        {9600, "COFFEE_IMG_CLAPBOARD02"}, {1600, "COFFEE_IMG_CLAPBOARD01"}, {1600, "COFFEE_IMG_CLAPBOARD"},
        {1600, "COFFEE_IMG_CLAPBOARD01"}, {m_nScene == 2 ? 1600 : 6400, "COFFEE_IMG_CLAPBOARD02"}};
    int half = m_nSize / 2;
    for (const auto &clap : claps) {
        Step step = { clap.m_nTime, { { ACTOR_CLAPBOARD, clap.m_szImage, 1, left + half * 10, top + half * 2, 0, 0 },
                                      { ACTOR_NUMBER, number, 1, left + half * 10 - half / 2, top + half * 2 - half / 2, 0, 0 } } };
        if (&clap != &claps[4])     // the name is gone first
            step.m_Moves.push_back({ ACTOR_TEXT, text, 1, left + half * 11, top + half, 0, 0 });
        m_Steps.push_back(step);
    }
}

// 0x2fb190, with the times from GetTableInfo (0x2c3c4c): the three scenes, for the size of the page. (In the game the names of
// the first two jump into a corner while the board claps.)
void CCoffeebreakLoop::InitScene()
{
    static const struct { const char *m_szNumber, *m_szText; } titles[SCENES] = {{"COFFEE_IMG_NUM_ONE", "COFFEE_IMG_TEXT_THEY_MEET"},
        {"COFFEE_IMG_NUM_TWO", "COFFEE_IMG_TEXT_THE_CHASE"}, {"COFFEE_IMG_NUM_THREE", "COFFEE_IMG_TEXT_JUNIOR"}};
    static const char PAC_LEFT[] = "COFFEE_IMG_PAC_LEFT", PAC_RIGHT[] = "COFFEE_IMG_PAC_RIGHT", PAC_UP[] = "COFFEE_IMG_PAC_UP";
    static const char MSPAC_LEFT[] = "COFFEE_IMG_MSPAC_LEFT", MSPAC_RIGHT[] = "COFFEE_IMG_MSPAC_RIGHT", MSPAC_UP[] = "COFFEE_IMG_MSPAC_UP";
    static const char INKY_LEFT[] = "COFFEE_IMG_INKY_LEFT", INKY_RIGHT[] = "COFFEE_IMG_INKY_RIGHT";
    static const char PINKY_LEFT[] = "COFFEE_IMG_PINKY_LEFT", PINKY_RIGHT[] = "COFFEE_IMG_PINKY_RIGHT";
    CBridge *bridge = CBridge::GetInstance();
    MomongaSprite *sprite = PacManTEWindow::GetInstance()->GetPooledSprite(ResourcesPool::SPRITE_COFFEEBREAK);
    int size = sprite->GetFrameWidth(sprite->GetFrameByName("COFFEE_IMG_PAC_LEFT3"));
    size = m_nSize = size + size % 2;
    bool wide = bridge->m_nHeight < bridge->m_nWidth;
    int width = wide ? bridge->m_nPlayWidth : bridge->m_nWidth;
    int height = bridge->m_nPlayHeight;
    int left = wide ? bridge->m_nMazeX - (width - bridge->m_nTileSize * 28) / 2 : 0;
    int right = left + width;
    int upper = height / 3;
    int lower = height / 3 * 2;
    m_Steps.clear();
    AddClapboard(titles[m_nScene].m_szNumber, titles[m_nScene].m_szText, left, upper);

    if (m_nScene == 0) {
        // each is chased by a monster; then they run into each other
        m_Steps.push_back({ 59200, {
            { ACTOR_PAC, PAC_RIGHT, 4, left - size, upper, GetSpeed(59200, width + size * 3 + size / 2), 0 },
            { ACTOR_INKY, INKY_RIGHT, 2, left - size * 5, upper, GetSpeed(59200, width + size * 6 + size / 2), 0 },
            { ACTOR_MSPAC, MSPAC_LEFT, 4, right + size, lower, GetSpeed(-59200, width + size * 3 + size / 2), 0 },
            { ACTOR_PINKY, PINKY_LEFT, 2, right + size * 5, lower, GetSpeed(-59200, width + size * 6 + size / 2), 0 } } });
        int half = width / 2 - size / 2;
        m_Steps.push_back({ 36000, {
            { ACTOR_PAC, PAC_LEFT, 4, right + size, height / 2, GetSpeed(-36000, half + size), 0 },
            { ACTOR_INKY, INKY_LEFT, 2, right + size * 5, height / 2, GetSpeed(-44000, half + size * 5), 0 },
            { ACTOR_MSPAC, MSPAC_RIGHT, 4, left - size, height / 2, GetSpeed(36000, half + size), 0 },
            { ACTOR_PINKY, PINKY_RIGHT, 2, left - size * 5, height / 2, GetSpeed(44000, half + size * 5), 0 } } });
        int up = GetSpeed(-13760, height / 2 - upper + size * 2);
        m_Steps.push_back({ 8000, {
            { ACTOR_PAC, PAC_UP, 4, left + width / 2 + size / 2, AS_BEFORE, 0, up },
            { ACTOR_INKY, INKY_LEFT, 2, AS_BEFORE, AS_BEFORE, AS_BEFORE, AS_BEFORE },
            { ACTOR_MSPAC, MSPAC_UP, 4, left + width / 2 - size / 2, AS_BEFORE, 0, up },
            { ACTOR_PINKY, PINKY_RIGHT, 2, AS_BEFORE, AS_BEFORE, AS_BEFORE, AS_BEFORE } } });
        // the monsters bounce off, up and down three times
        static const int bounces[6] = {-28000, 24000, -28000, 28000, -28000, 28000};
        for (int i = 0; i < 6; i++) {
            int y = i == 2 || i == 4 ? height / 2 : (int)AS_BEFORE;
            int across = i == 0 ? GetSpeed(48000, width) : (int)AS_BEFORE;
            m_Steps.push_back({ 960, {
                { ACTOR_PAC, PAC_UP, 4, AS_BEFORE, AS_BEFORE, AS_BEFORE, AS_BEFORE },
                { ACTOR_INKY, INKY_LEFT, 2, AS_BEFORE, y, across, GetSpeed(bounces[i], height) },
                { ACTOR_MSPAC, MSPAC_UP, 4, AS_BEFORE, AS_BEFORE, AS_BEFORE, AS_BEFORE },
                { ACTOR_PINKY, PINKY_RIGHT, 2, AS_BEFORE, y, i == 0 ? -across : across, GetSpeed(bounces[i], height) } } });
        }
        m_Steps.push_back({ 12000, {
            { ACTOR_PAC, PAC_LEFT, 4, AS_BEFORE, upper - size * 2, 0, 0 },
            { ACTOR_MSPAC, MSPAC_RIGHT, 4, AS_BEFORE, upper - size * 2, 0, 0 },
            { ACTOR_HEART, "COFFEE_IMG_HEART", 1, left + width / 2, upper - size * 2 - 3, 0, 0 } } });
    } else if (m_nScene == 1) {
        // they run after each other, to and fro, and faster in the end
        static const struct { int m_nWait, m_nTime; } runs[5] = {{48000, 24000}, {38400, 24000}, {38400, 24000}, {38400, 19200}, {0, 41600}};
        int half = size / 2;
        int slow = GetSpeed(24000, width + size * 5), slower = GetSpeed(24000, width + size * 7), fast = GetSpeed(9600, width + size * 7);
        const std::vector<Move> moves[5] = {
            { { ACTOR_PAC, PAC_RIGHT, 4, left - size, upper, slow, 0 }, { ACTOR_MSPAC, MSPAC_RIGHT, 4, left - size * 6, upper, slower, 0 } },
            { { ACTOR_MSPAC, MSPAC_LEFT, 4, right + size, lower, -slow, 0 }, { ACTOR_PAC, PAC_LEFT, 4, right + size * 6, lower, -slower, 0 } },
            { { ACTOR_PAC, PAC_RIGHT, 4, left - size, lower - half * 4, slow, 0 },
              { ACTOR_MSPAC, MSPAC_RIGHT, 4, left - size * 6, lower - half * 4, slower, 0 } },
            { { ACTOR_MSPAC, MSPAC_LEFT, 4, right + size, upper + half * 2, -fast, 0 },
              { ACTOR_PAC, PAC_LEFT, 4, right + size * 8, upper + half * 2, -fast, 0 } },
            { { ACTOR_PAC, PAC_RIGHT, 4, left - size, lower + half * 2, fast, 0 },
              { ACTOR_MSPAC, MSPAC_RIGHT, 4, left - size * 8, lower + half * 2, fast, 0 } } };
        for (int i = 0; i < 5; i++) {
            if (runs[i].m_nWait != 0)
                m_Steps.push_back({ runs[i].m_nWait, {} });
            m_Steps.push_back({ runs[i].m_nTime, moves[i] });
        }
    } else {
        // a stork flies over and lets its bundle fall, which bounces towards them
        int half = size / 2;
        const Move pac = { ACTOR_PAC, "COFFEE_IMG_PAC_RIGHT_FROZEN", 1, left + half, lower, 0, 0 };
        const Move mspac = { ACTOR_MSPAC, "COFFEE_IMG_MSPAC_RIGHT_FROZEN", 1, left + half * 4, lower, 0, 0 };
        static const char STORK[] = "COFFEE_IMG_STORK", BAG[] = "COFFEE_IMG_BABYBAG";
        m_Steps.push_back({ 27200, { pac, mspac, { ACTOR_STORK, STORK, 2, right + half * 8, upper, GetSpeed(-52800, width), 0 },
                                     { ACTOR_BABY, BAG, 1, right + half * 8, upper + half + 2, GetSpeed(-52800, width), 0 } } });
        m_Steps.push_back({ 24000, { pac, mspac, { ACTOR_STORK, STORK, 2, AS_BEFORE, AS_BEFORE, GetSpeed(-36800, width), AS_BEFORE },
                                     { ACTOR_BABY, BAG, 1, AS_BEFORE, AS_BEFORE, GetSpeed(-112000, width),
                                       GetSpeed(24000, size / 2 + lower - upper - half * 2) } } });
        for (int i = 0; i < 6; i++) {
            m_Steps.push_back({ 1440, { pac, mspac, { ACTOR_STORK, STORK, 2, AS_BEFORE, AS_BEFORE, AS_BEFORE, AS_BEFORE },
                { ACTOR_BABY, BAG, 1, AS_BEFORE, i == 2 || i == 4 ? lower + size / 2 : (int)AS_BEFORE,
                  i == 0 ? GetSpeed(-104000, width) : (int)AS_BEFORE, GetSpeed(i % 2 == 0 ? -72000 : 72000, height) } } });
        }
        m_Steps.push_back({ 16000, { pac, mspac, { ACTOR_BABY, "COFFEE_IMG_BABY", 1, AS_BEFORE, lower + size / 2, 0, 0 } } });
    }
}

// 0x2fcc20 (InitSceneData), with the part of 0x2fcf78 that starts the music as the board claps. (The game starts that of the
// second scene at its ninth step, though it is as long as the scene.)
void CCoffeebreakLoop::InitStep()
{
    if (m_nStep == MUSIC_STEP)
        SoundLoader::GetInstance()->PlaySound(SCENE_SOUNDS[m_nScene]);
    for (const Move &move : m_Steps[(size_t)m_nStep].m_Moves) {
        Actor &actor = m_Actors[move.m_nActor];
        actor.m_nWaitX = actor.m_nWaitY = 0;
        actor.m_nX = move.m_nX == AS_BEFORE ? actor.m_nX : move.m_nX;
        actor.m_nY = move.m_nY == AS_BEFORE ? actor.m_nY : move.m_nY;
        actor.m_nTimeX = move.m_nTimeX == AS_BEFORE ? actor.m_nTimeX : move.m_nTimeX;
        actor.m_nTimeY = move.m_nTimeY == AS_BEFORE ? actor.m_nTimeY : move.m_nTimeY;
    }
}

// 0x2c3d18 and 0x2c3d98 (GetNumberPixelsMovedX and Y)
int CCoffeebreakLoop::MovePixels(int &wait, int timeForOne)
{
    if (timeForOne == 0)
        return 0;
    int pixels = wait / abs(timeForOne);
    wait = wait % abs(timeForOne);
    return timeForOne < 0 ? -pixels : pixels;
}

// part of 0x2fcf78 (UpdateScene)
void CCoffeebreakLoop::MoveActors(int time)
{
    for (const Move &move : m_Steps[(size_t)m_nStep].m_Moves) {
        Actor &actor = m_Actors[move.m_nActor];
        actor.m_nWaitX = actor.m_nWaitX + time;
        actor.m_nWaitY = actor.m_nWaitY + time;
        actor.m_nX = actor.m_nX + MovePixels(actor.m_nWaitX, actor.m_nTimeX);
        actor.m_nY = actor.m_nY + MovePixels(actor.m_nWaitY, actor.m_nTimeY);
    }
}

// 0x2fd2cc, with UpdatePositions (0x2fd1fc) and UpdateScene (0x2fcf78): after the last step the music may go on for a second
void CCoffeebreakLoop::FrameProc(int ticks)
{
    int time = ticks * TIME_SCALE;
    int imageTime = m_nScene == 2 ? 2400 : 960;
    m_nImageTime = m_nImageTime + time;
    m_nImage = m_nImage + m_nImageTime / imageTime;
    m_nImageTime = m_nImageTime % imageTime;
    while (0 < time && m_nStep < (int)m_Steps.size()) {
        int part = std::min(time, m_Steps[(size_t)m_nStep].m_nTime - m_nStepTime);
        MoveActors(part);
        time = time - part;
        m_nStepTime = m_nStepTime + part;
        if (m_nStepTime < m_Steps[(size_t)m_nStep].m_nTime)
            break;
        m_nStepTime = 0;
        m_nStep = m_nStep + 1;
        if (m_nStep < (int)m_Steps.size())
            InitStep();
    }
    if (m_nStep < (int)m_Steps.size())
        return;
    m_nEndTime = m_nEndTime - ticks;
    if (0 < m_nEndTime && SoundLoader::GetInstance()->IsSoundPlaying(SCENE_SOUNDS[m_nScene]))
        return;
    SoundLoader::GetInstance()->StopAllSounds();
    m_bPlaying = false;
}

// 0x40e560, with CAnimationData's Draw (0x40a158)
void CCoffeebreakLoop::Paint(Renderer *renderer)
{
    CBridge *bridge = CBridge::GetInstance();
    MomongaSprite *sprite = PacManTEWindow::GetInstance()->GetPooledSprite(ResourcesPool::SPRITE_COFFEEBREAK);
    bool wide = bridge->m_nHeight < bridge->m_nWidth;
    renderer->PushClipState();
    if (wide)
        renderer->SetClip(bridge->m_nMazeX - (bridge->m_nPlayWidth - bridge->m_nTileSize * 28) / 2, 0, bridge->m_nPlayWidth, bridge->m_nHeight, false);
    renderer->PushColor();
    renderer->SetColor(Color(Color::BLACK));
    renderer->FillRect(0, 0, bridge->m_nWidth, bridge->m_nHeight);
    renderer->PopColor();
    bridge->m_pGameLoop->DrawFruitsList();
    if (m_nStep < (int)m_Steps.size()) {
        for (const Move &move : m_Steps[(size_t)m_nStep].m_Moves) {
            const Actor &actor = m_Actors[move.m_nActor];
            int frame = sprite->GetFrameByName(move.m_szImage);
            sprite->PaintFrame(frame + m_nImage % move.m_nImages, actor.m_nX - move.m_nImages / 2, actor.m_nY - m_nSize / 2, 0);
        }
    }
    renderer->PopClipState();
}
