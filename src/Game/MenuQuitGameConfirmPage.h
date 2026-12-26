// MenuQuitGameConfirmPage (libfmk.so, arm64): asks over the pause page whether to leave the game.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuQuitGameConfirmPage : public CustomMenuPage
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuQuitGameConfirmPage();
    ~MenuQuitGameConfirmPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    void CreateMenu();
};
