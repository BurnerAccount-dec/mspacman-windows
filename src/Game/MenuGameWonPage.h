// MenuGameWonPage (libfmk.so, arm64): after the last stage, before the results.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuGameWonPage : public CustomMenuPage
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuGameWonPage();
    ~MenuGameWonPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    void CreateMenu();
};
