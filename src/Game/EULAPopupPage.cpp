// EULAPopupPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/EULAPopupPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Kernel/Root.h"

using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *EULAPopupPage::CD;

// 0x3d4968
EULAPopupPage::EULAPopupPage()
{
    SetSuportsAds(false);
}

// 0x3d4afc
EULAPopupPage::~EULAPopupPage()
{
}

// 0x3d4a14
void *EULAPopupPage::InstantiateClass()
{
    return new EULAPopupPage();
}

// 0x2b3f48
ClassDesc *EULAPopupPage::GetCD()
{
    return CD;
}

// 0x3645cc
bool EULAPopupPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354d8c
bool EULAPopupPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fcec4, with EULAPopup (0x3ea5e0): the text has a link to the terms in it, which opens in the browser. (The game puts an unseen
// button over the link, and its buttons at places measured for one size of screen.)
void EULAPopupPage::OnPageLoaded()
{
    SetBackgroundType(BACKGROUND_POPUP, "EULA_TEXT_PREMIUM", 1);
    AddSimpleMenuButton("pac-man", "EULA_TEXT_PLAYNOW", ACTION_AGREE, 0, 0);
    CustomMenuPage::OnPageLoaded();
}

// 0x3ecda4. Back ends the program, as the text asks those who do not agree to do. (In the game it does nothing.)
void EULAPopupPage::DoAction(unsigned int action)
{
    if (action == ACTION_AGREE) {
        PacManTEWindow::GetInstance()->SetEulaPopupSeen();
        PacManTEWindow::GetInstance()->GetGameInstance()->DoBackFromPage(this, false);
    } else if (action == ACTION_BACK) {
        NamcoWorks::System::Kernel::Root::Shutdown(false);
    }
}
