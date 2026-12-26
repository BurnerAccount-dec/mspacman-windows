// MenuTutorialPage (libfmk.so, arm64): how the game is played, shown before the first game.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuTutorialPage : public CustomMenuPage
{
public:
    int m_nScrollSpeed;     // 0x7c4: of a key, for the page's height

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuTutorialPage();
    ~MenuTutorialPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;
    void ProcessInputEvent(int input) override;

private:
    void CreateMenu();
};
