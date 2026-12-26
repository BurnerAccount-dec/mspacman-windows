// MenuPausePage (libfmk.so, arm64): the game stands still, and can be gone on with or left.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuPausePage : public CustomMenuPage
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuPausePage();
    ~MenuPausePage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;
    int OnUpdate(long long ticks) override;
    bool IsSafeToShowAchievements();

private:
    long long m_nTime;      // since the page came up

    void CreateMenu();
    void ResumeGame();
};
