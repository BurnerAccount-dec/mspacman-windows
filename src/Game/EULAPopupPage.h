// EULAPopupPage (libfmk.so, arm64): the first time the game is started, asks the player to agree to the terms before it goes on.
#pragma once
#include "Game/CustomMenuPage.h"

class EULAPopupPage : public CustomMenuPage
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    EULAPopupPage();
    ~EULAPopupPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
};
