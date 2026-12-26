// MenuResultPage (libfmk.so, arm64): after a game, its score and the best one of its difficulty.
#pragma once
#include "Game/CustomMenuPage.h"
#include <vector>

class MenuResultPage : public CustomMenuPage
{
public:
    int m_nScore;       // 0x7f0
    bool m_bBest;       // 0x7f8: of its difficulty

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    explicit MenuResultPage(int score, bool best);
    ~MenuResultPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    void CreateMenu();
    void AddNewAchievements(const std::vector<int> &achievements, int x, int y, int width, int height);
    void AddScores(int x, int y, int width, int height, int line);
    void AddTableRow(NamcoWorks::Grin::LayeredWidget *table, const NamcoWorksApi::Types::StringUTF8 &name,
                     const NamcoWorksApi::Types::StringUTF8 &score, int y, int nameWidth, int scoreWidth);
};
