// Achievements, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/Achievements.h"
#include "Game/AchievementsWidget.h"
#include "Game/CBridge.h"
#include "Game/GamePage.h"
#include "Game/MenuPausePage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/SaveGame.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include <algorithm>

using NamcoWorks::Grin::Desktop;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Text::TextManager;
using NamcoWorksApi::Streams::RMSStream;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;

// 0x3ab6cc: the names their icons and texts have, and how often each has to be done
static const struct { const char *m_szName; int m_nGoal; } definitions[Achievements::COUNT] = {
    {"BEGINNERS_LUCK", 1},       {"THEY_MEET", 1},         {"THE_CHASE", 1},
    {"JUNIOR", 1},               {"THERE_AND_BACK_AGAIN", 1}, {"NO_BETTER_BLUES", 1},
    {"FULL_CIRCLE", 1},          {"FIFTY_K_STREAK", 1},    {"ONE_HUNDRED_K_RUN", 1},
    {"MS_MARATHON", 1},          {"CHERRY_CHAMP", 1},      {"BERRY_GOOD", 1},
    {"I_DIDNT_SAY_BANANA", 1},   {"WHAT_A_TWIST", 1},      {"KEEPS_THE_DOCTOR_AWAY", 1},
    {"A_SINGLE_PEAR", 1},        {"VERY_APPEALING", 1},    {"FRUITASTIC", 1},
    {"MS_FRUIT_FINDER", 50},     {"MS_FRUIT_FANATIC", 100}, {"GHOST_WITH_THE_MOST", 1},
    {"MS_MEAN_STREAK", 1},       {"MS_GHOST_GOURMAND", 50}, {"MS_GHOST_GLUTTON", 100},
    {"MS_GHOST_GORGER", 272},    {"BLUE_BEGINNER", 1},     {"UPSIDE_DOWNER", 1},
};

enum { TIME_BETWEEN = 2000 };       // two notifications

Achievements *Achievements::m_pKernelModuleInst;
ClassDesc *Achievements::CD;
const char *Achievements::m_szFileName = "mspacmana01.sav";

// 0x425954, with Init (0x4254b8)
Achievements::Achievements() : m_Entries(), m_nGhostsInStage(0), m_nFruitsInStage(0), m_pWidget(nullptr), m_nTime(TIME_BETWEEN)
{
    m_pKernelModuleInst = this;
}

// 0x425aec
Achievements::~Achievements()
{
    m_pKernelModuleInst = nullptr;
}

// 0x425aa8
void *Achievements::InstantiateClass()
{
    return new Achievements();
}

// 0x2b38d4
ClassDesc *Achievements::GetCD()
{
    return CD;
}

// 0x3638f4
bool Achievements::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359408
bool Achievements::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x36a380. (The game reads the file with the other saved state, and takes over the one of its earlier versions.)
int Achievements::Start()
{
    LoadAchievements();
    return 1;
}

// 0x2b4794
int Achievements::Stop()
{
    Flush();
    return 0;
}

// ---------------------------------------------------------------- what they are

// no function of its own in the game
int Achievements::GetGoal(int id)
{
    return definitions[id].m_nGoal;
}

// 0x2ea554
const char *Achievements::GetAchievementIconName(int id)
{
    return definitions[id].m_szName;
}

// 0x2ea52c, with InitTexts (0x3f1ec0)
StringUTF8 Achievements::GetAchievementName(int id)
{
    return *TextManager::m_pKernelModuleInst->GetString(String("ACHIEVEMENT_") + String(definitions[id].m_szName) + String("_TITLE"));
}

// 0x2ea540, with InitTexts
StringUTF8 Achievements::GetAchievementDescription(int id)
{
    return *TextManager::m_pKernelModuleInst->GetString(String("ACHIEVEMENT_") + String(definitions[id].m_szName) + String("_DESCRIPTION"));
}

// ---------------------------------------------------------------- counting

// 0x2c33a4: not in the demo
bool Achievements::ShouldCountAchievements()
{
    return CBridge::GetInstance() == nullptr || !CBridge::GetInstance()->m_bDemo;
}

// 0x2ea37c
bool Achievements::IsCompleted(int id)
{
    return definitions[id].m_nGoal <= m_Entries[id].m_nCount;
}

// 0x33ec14, with the manager's (0x2bc10c)
void Achievements::Increase(int id, int count)
{
    if (!ShouldCountAchievements() || IsCompleted(id))
        return;
    Entry &entry = m_Entries[id];
    entry.m_nCount = std::min(entry.m_nCount + count, definitions[id].m_nGoal);
    if (IsCompleted(id)) {
        entry.m_bNew = true;
        m_ToShow.push_back(id);
    }
}

// 0x2e9a50
void Achievements::Complete(int id)
{
    Increase(id, definitions[id].m_nGoal);
}

// 0x33f6f0
std::vector<int> Achievements::GetNewAchievements()
{
    std::vector<int> ids;
    for (int id = 0; id < COUNT; id++) {
        if (m_Entries[id].m_bNew)
            ids.push_back(id);
    }
    return ids;
}

// 0x2ea4c8
void Achievements::ClearNewAchievements()
{
    for (Entry &entry : m_Entries)
        entry.m_bNew = false;
}

// 0x334860: a version, and the count of each
void Achievements::LoadAchievements()
{
    RMSStream stream(m_szFileName);
    if (!stream.Open(RMSStream::OPEN_READ))
        return;
    if (stream.Size() == (int)sizeof(int) * (COUNT + 1)) {
        stream.ReadUInt32();
        for (int id = 0; id < COUNT; id++)
            m_Entries[id].m_nCount = std::max(0, std::min((int)stream.ReadUInt32(), definitions[id].m_nGoal));
    }
    stream.Close();
}

// 0x334238
void Achievements::Flush()
{
    RMSStream stream(m_szFileName);
    if (!stream.Open(RMSStream::OPEN_WRITE))
        return;
    stream.WriteInt32(SaveGame::VERSION);
    for (const Entry &entry : m_Entries)
        stream.WriteUInt32((unsigned int)entry.m_nCount);
    stream.Close();
}

// ---------------------------------------------------------------- what happens in the game

// 0x2cc000
void Achievements::OnGameStart()
{
    m_nGhostsInStage = 0;
    m_nFruitsInStage = 0;
}

// 0x2e9ae4
void Achievements::OnStageStart(int stage)
{
    m_nGhostsInStage = 0;
    m_nFruitsInStage = 0;
    if (stage == 0 && PacManTEWindow::GetInstance()->m_bHiddenFirstMaze)
        Complete(BLUE_BEGINNER);
}

// 0x2e9f6c, with OnStageEnd_MsPacman (0x2e9eec)
void Achievements::OnStageEnd(int stage)
{
    static const struct { int m_nStage, m_nId; } stages[] = {
        {0, BEGINNERS_LUCK}, {1, THEY_MEET}, {4, THE_CHASE}, {8, JUNIOR}, {12, THERE_AND_BACK_AGAIN}, {16, NO_BETTER_BLUES},
        {132, UPSIDE_DOWNER}, {254, FULL_CIRCLE}};
    for (const auto &entry : stages) {
        if (entry.m_nStage == stage)
            Complete(entry.m_nId);
    }
}

// 0x32c04c, with OnEatFruit_MsPacman (0x32bd74): the fruit by its picture
void Achievements::OnEatFruit(int frame)
{
    static const struct { const char *m_szFruit; int m_nId; } fruits[] = {
        {"ID1_CHERRIES", CHERRY_CHAMP}, {"ID2_STRAWBERRY", BERRY_GOOD}, {"ID3_PEACH", I_DIDNT_SAY_BANANA}, {"ID4_APPLE", KEEPS_THE_DOCTOR_AWAY},
        {"ID6_PRETZEL", WHAT_A_TWIST}, {"ID7_PEAR", A_SINGLE_PEAR}, {"ID8_BANANA", VERY_APPEALING}};
    m_nFruitsInStage = m_nFruitsInStage + 1;
    if (1 < m_nFruitsInStage)
        Complete(FRUITASTIC);
    Increase(MS_FRUIT_FINDER, 1);
    Increase(MS_FRUIT_FANATIC, 1);
    for (const auto &fruit : fruits) {
        if (PacManTEWindow::GetInstance()->GetPooledSprite(ResourcesPool::SPRITE_FRUITS)->GetFrameByName(fruit.m_szFruit) == frame)
            Complete(fruit.m_nId);
    }
}

// 0x2ea270: all four with one power pellet give 1600 points for the last
void Achievements::OnEatGhost(int withThisPellet)
{
    m_nGhostsInStage = m_nGhostsInStage + 1;
    if (15 < m_nGhostsInStage)
        Complete(MS_MEAN_STREAK);
    Increase(MS_GHOST_GOURMAND, 1);
    Increase(MS_GHOST_GLUTTON, 1);
    Increase(MS_GHOST_GORGER, 1);
    if (withThisPellet == 4)
        Complete(GHOST_WITH_THE_MOST);
}

// 0x2ea1e8, with OnUpdateScore (0x2ea148). The page with the results shows what is new, so no notifications come after it.
void Achievements::OnGameEnd(int score)
{
    if (50000 <= score)
        Complete(FIFTY_K_STREAK);
    if (100000 <= score)
        Complete(ONE_HUNDRED_K_RUN);
    if (150000 <= score)
        Complete(MS_MARATHON);
    Flush();
    m_ToShow.clear();
}

// ---------------------------------------------------------------- the notifications

// 0x3f1d7c
int Achievements::OnTick(long long ticks)
{
    KernelModule::OnTick(ticks);
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    if (window != nullptr && window->m_bInitialized)
        OnUpdateNotification(ticks);
    return 0;
}

// 0x2db7c8: not over the game or a question, and on the pause page only after a while
bool Achievements::CanShowNotification()
{
    PacManTEAPP *game = PacManTEWindow::GetInstance()->GetGameInstance();
    NamcoWorks::Application::Page *page = game->m_pCurrentPage;
    if (page == nullptr || game->IsLoadingPageVisible() || page->IsKindOf(GamePage::CD) || Desktop::m_pInstance->GetModalWidget() != nullptr)
        return false;
    return !page->IsKindOf(MenuPausePage::CD) || ((MenuPausePage *)page)->IsSafeToShowAchievements();
}

// 0x3f1c0c, with interpolateKF and its times (0x5ba1b8): it comes down from above the window, stays for two seconds and goes
void Achievements::OnUpdateNotification(long long ticks)
{
    enum { DOWN = 300, STAY = 2000, UP = 200 };
    m_nTime = m_nTime + ticks;
    if (m_pWidget == nullptr) {
        if (m_ToShow.empty() || m_nTime < TIME_BETWEEN || !CanShowNotification())
            return;
        m_pWidget = new AchievementsWidget(GetAchievementName(m_ToShow.front()));
        m_ToShow.pop_front();
        m_nTime = 0;
    }
    if (DOWN + STAY + UP <= m_nTime) {
        delete m_pWidget;       // it clears m_pWidget
        m_nTime = 0;
        return;
    }
    float down = 0.1f;      // of its height; -1 is out of sight
    if (m_nTime < DOWN)
        down = -1.0f + 1.1f * (float)m_nTime / (float)DOWN;
    else if (DOWN + STAY < m_nTime)
        down = 0.1f - 1.1f * (float)(m_nTime - DOWN - STAY) / (float)UP;
    int height = m_pWidget->m_Layout.bottom - m_pWidget->m_Layout.top;
    m_pWidget->SetPosition(m_pWidget->m_Layout.left, (int)((float)height * down));
}
