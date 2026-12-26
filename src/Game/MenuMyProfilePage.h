// MenuMyProfilePage (libfmk.so, arm64): leads to the player's best scores. (And to the achievements, which are not there yet.)
#pragma once
#include "Game/CustomMenuPage.h"

class MenuMyProfilePage : public CustomMenuPage
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuMyProfilePage();
    ~MenuMyProfilePage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    void CreateMenu();
};
