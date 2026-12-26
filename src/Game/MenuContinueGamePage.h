// MenuContinueGamePage (libfmk.so, arm64): when the last life is lost, asks whether to go on. That can be done three times in a game.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuContinueGamePage : public CustomMenuPage
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuContinueGamePage();
    ~MenuContinueGamePage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;
    static void CreateCongratsArea(CustomMenuPage *page, bool won);

private:
    void CreateMenu();
};
