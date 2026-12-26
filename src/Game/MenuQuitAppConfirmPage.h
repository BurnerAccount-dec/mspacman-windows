// MenuQuitAppConfirmPage (libfmk.so, arm64): asks over the main menu whether to end the game.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuQuitAppConfirmPage : public CustomMenuPage
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuQuitAppConfirmPage();
    ~MenuQuitAppConfirmPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    void CreateMenu();
};
