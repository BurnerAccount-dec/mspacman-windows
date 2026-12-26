// MenuQuitGameConfirmPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuQuitGameConfirmPage.h"
#include "Game/CBridge.h"
#include "Game/MenuMainPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuQuitGameConfirmPage::CD;

// 0x3d6f38
MenuQuitGameConfirmPage::MenuQuitGameConfirmPage()
{
    SetSuportsAds(false);
}

// 0x3d71cc
MenuQuitGameConfirmPage::~MenuQuitGameConfirmPage()
{
}

// 0x3d7134
void *MenuQuitGameConfirmPage::InstantiateClass()
{
    return new MenuQuitGameConfirmPage();
}

// 0x2b3c38
ClassDesc *MenuQuitGameConfirmPage::GetCD()
{
    return CD;
}

// 0x363f3c
bool MenuQuitGameConfirmPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35460c
bool MenuQuitGameConfirmPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fda04
void MenuQuitGameConfirmPage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x3fd81c: "no" is the current button
void MenuQuitGameConfirmPage::CreateMenu()
{
    SetBackgroundType(BACKGROUND_POPUP, "EXIT_CONFIRM", 2);
    AddSimpleMenuButton("clyde", "YES", ACTION_CONTINUE, 0, 0);
    AddSimpleMenuButton("galaxian", "NO", ACTION_BACK, 1, 1);
    m_nCurrentButtonId = 1;
    ChangeCurrentMenuOption();
}

// 0x3f2d08
void MenuQuitGameConfirmPage::DoAction(unsigned int action)
{
    PacManTEAPP *game = PacManTEWindow::GetInstance()->GetGameInstance();
    if (action == ACTION_CONTINUE) {
        game->CloseModal(this);
        PacManTEWindow::GetInstance()->SetSavedGameState(GAME_STATE_NONE);
        CBridge::GetInstance()->FromMenuAbandonGame();
        game->NavigateBackToPage(MenuMainPage::CD, false);
    } else if (action == ACTION_BACK) {
        game->DoBackFromPage(this, false);
    }
}
