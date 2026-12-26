// MenuQuitAppConfirmPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuQuitAppConfirmPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

using NamcoWorks::System::Kernel::Root;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuQuitAppConfirmPage::CD;

// 0x3d6dec
MenuQuitAppConfirmPage::MenuQuitAppConfirmPage()
{
    SetSuportsAds(false);
}

// 0x3d6ea4
MenuQuitAppConfirmPage::~MenuQuitAppConfirmPage()
{
}

// 0x3d6e60
void *MenuQuitAppConfirmPage::InstantiateClass()
{
    return new MenuQuitAppConfirmPage();
}

// 0x2b3c60
ClassDesc *MenuQuitAppConfirmPage::GetCD()
{
    return CD;
}

// 0x363f90
bool MenuQuitAppConfirmPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35466c
bool MenuQuitAppConfirmPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fd7fc
void MenuQuitAppConfirmPage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x3fd614: "no" is the current button
void MenuQuitAppConfirmPage::CreateMenu()
{
    SetBackgroundType(BACKGROUND_POPUP, "EXIT_APP_CONFIRM", 2);
    AddSimpleMenuButton("clyde", "YES", ACTION_CONTINUE, 0, 0);
    AddSimpleMenuButton("galaxian", "NO", ACTION_BACK, 1, 1);
    m_nCurrentButtonId = 1;
    ChangeCurrentMenuOption();
}

// 0x42c970
void MenuQuitAppConfirmPage::DoAction(unsigned int action)
{
    if (action == ACTION_CONTINUE)
        Root::Shutdown(false);
    else if (action == ACTION_BACK)
        PacManTEWindow::GetInstance()->GetGameInstance()->DoBackFromPage(this, false);
}
