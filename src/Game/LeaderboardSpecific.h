// LeaderboardSpecific, with NamcoWorks::Modules::LeaderboardManager::LeaderboardManagerClass (libfmk.so, arm64): the best
// scores, 50 for each difficulty, in a file of their own. (The game has a list for each of its packs, too, and fetches
// those of other players.)
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"
#include <vector>

class LeaderboardSpecific : public NamcoWorks::System::Kernel::KernelModule
{
public:
    enum { BOARDS = 3, SCORES = 50 };

    std::vector<unsigned int> m_Scores[BOARDS];     // 0x78: from the best; by difficulty: 0 easy, 1 normal, 2 original

    static LeaderboardSpecific *m_pKernelModuleInst;
    static NamcoWorks::System::Reflection::ClassDesc *CD;
    static const char *m_szFileName;

    LeaderboardSpecific();
    ~LeaderboardSpecific() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int Start() override;
    unsigned int GetHighScore(int board);
    void RegisterScore(int board, unsigned int score);

private:
    void SetScore(int board, unsigned int score);
    bool Load();
    void Save();
};
