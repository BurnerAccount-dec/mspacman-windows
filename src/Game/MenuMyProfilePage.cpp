// MenuMyProfilePage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuMyProfilePage.h"
#include "Game/MenuMyProfileAchievementsPage.h"
#include "Game/MenuMyProfileHighscorePage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuMyProfilePage::CD;

// 0x3d3f08
MenuMyProfilePage::MenuMyProfilePage()
{
    SetSuportsAds(false);
}

// 0x3d6a68
MenuMyProfilePage::~MenuMyProfilePage()
{
}

// 0x3d3f54
void *MenuMyProfilePage::InstantiateClass()
{
    return new MenuMyProfilePage();
}

// 0x2b3f70
ClassDesc *MenuMyProfilePage::GetCD()
{
    return CD;
}

// 0x3640e0
bool MenuMyProfilePage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3547ec
bool MenuMyProfilePage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fb7e4
void MenuMyProfilePage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x3fb4bc
void MenuMyProfilePage::CreateMenu()
{
    SetBackgroundType(BACKGROUND_MENU, "MSA");
    AddSimpleMenuButton("cherry", "PROFILE_HIGHSCORE", ACTION_HIGH_SCORES, 0, 0);
    AddSimpleMenuButton("inky", "PROFILE_ACHIEVEMENTS", ACTION_ACHIEVEMENTS, 1, 1);
    AddSimpleMenuButton("blinky", "BACK", ACTION_BACK, 2, 2);
    CalculateMenuLogoZone();
    Widget *zone = GetZoneMenuLogo();
    SetMenuLogo(PacManTEWindow::GetInstance()->GetPooledImageCustomSized(ResourcesPool::IMAGE_OPTIONS_LOGO,
        zone->m_Layout.right - zone->m_Layout.left, zone->m_Layout.bottom - zone->m_Layout.top));
}

// 0x3d8b98: the page stays for the one not rewritten yet (the achievements)
void MenuMyProfilePage::DoAction(unsigned int action)
{
    PacManTEAPP *game = PacManTEWindow::GetInstance()->GetGameInstance();
    if (action == ACTION_HIGH_SCORES)
        game->SetPage(new MenuMyProfileHighscorePage(), false);
    else if (action == ACTION_ACHIEVEMENTS)
        game->SetPage(new MenuMyProfileAchievementsPage(), false);
    else if (action == ACTION_BACK)
        game->DoBackFromPage(this, false);
}
