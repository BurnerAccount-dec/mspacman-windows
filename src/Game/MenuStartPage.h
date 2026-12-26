// MenuStartPage (libfmk.so, arm64): what comes before a game: its difficulty, and the stage it starts at, up to the
// highest one reached.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuStartPage : public CustomMenuPage
{
public:
    int m_nLevel;                   // 0x7c0: from 1
    CustomMenuButton *m_pLevel;     // the game finds it by its place

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuStartPage();
    ~MenuStartPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    void CreateMenu();
};
