// Achievements, with NamcoWorks::Modules::AchievementsManager::AchievementsManagerClass (libfmk.so, arm64): the 27
// achievements and how far the player is with each, in a file of their own; and showing that one was reached.
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorksApi/Types/StringUTF8.h"
#include <deque>
#include <vector>

class AchievementsWidget;

class Achievements : public NamcoWorks::System::Kernel::KernelModule
{
public:
    enum {
        BEGINNERS_LUCK,         // the first stages and the ones after the scenes
        THEY_MEET,
        THE_CHASE,
        JUNIOR,
        THERE_AND_BACK_AGAIN,
        NO_BETTER_BLUES,
        FULL_CIRCLE,
        FIFTY_K_STREAK,         // points
        ONE_HUNDRED_K_RUN,
        MS_MARATHON,
        CHERRY_CHAMP,           // fruits
        BERRY_GOOD,
        I_DIDNT_SAY_BANANA,
        WHAT_A_TWIST,
        KEEPS_THE_DOCTOR_AWAY,
        A_SINGLE_PEAR,
        VERY_APPEALING,
        FRUITASTIC,
        MS_FRUIT_FINDER,
        MS_FRUIT_FANATIC,
        GHOST_WITH_THE_MOST,    // monsters
        MS_MEAN_STREAK,
        MS_GHOST_GOURMAND,
        MS_GHOST_GLUTTON,
        MS_GHOST_GORGER,
        BLUE_BEGINNER,          // the hidden maze
        UPSIDE_DOWNER,
        COUNT
    };

    struct Entry
    {
        int m_nCount;       // 0x08: up to its goal
        bool m_bNew;        // 0x6a: reached in this game
    };

    Entry m_Entries[COUNT];             // 0x70
    int m_nGhostsInStage;               // 0xd4
    int m_nFruitsInStage;               // 0x1d8
    std::deque<int> m_ToShow;           // 0x100
    AchievementsWidget *m_pWidget;      // 0xf8: the one that shows now

    static Achievements *m_pKernelModuleInst;
    static NamcoWorks::System::Reflection::ClassDesc *CD;
    static const char *m_szFileName;

    Achievements();
    ~Achievements() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int Start() override;
    int Stop() override;
    int OnTick(long long ticks) override;

    static int GetGoal(int id);
    static const char *GetAchievementIconName(int id);
    static NamcoWorksApi::Types::StringUTF8 GetAchievementName(int id);
    static NamcoWorksApi::Types::StringUTF8 GetAchievementDescription(int id);
    bool IsCompleted(int id);
    std::vector<int> GetNewAchievements();
    void ClearNewAchievements();
    void Flush();

    // what happens in the game
    void OnGameStart();
    void OnStageStart(int stage);
    void OnStageEnd(int stage);
    void OnEatFruit(int frame);
    void OnEatGhost(int withThisPellet);
    void OnGameEnd(int score);

private:
    long long m_nTime;                  // 0xf0: since the widget came, or since the last one went

    bool ShouldCountAchievements();
    void Increase(int id, int count);
    void Complete(int id);
    void LoadAchievements();
    bool CanShowNotification();
    void OnUpdateNotification(long long ticks);
};
