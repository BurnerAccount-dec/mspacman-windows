// MenuMainPage (libfmk.so, arm64): the main menu: play, options, the player's profile and help.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuMainPage : public CustomMenuPage
{
public:
    long long m_nTime;      // 0x7c0: since the page was last used

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuMainPage();
    ~MenuMainPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    void CreateMenu();
};
