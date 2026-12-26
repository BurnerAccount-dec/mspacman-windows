// MenuPausePage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuPausePage.h"
#include "Game/CBridge.h"
#include "Game/MenuHelpPage.h"
#include "Game/MenuMyProfilePage.h"
#include "Game/MenuOptionsPage.h"
#include "Game/MenuQuitGameConfirmPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuPausePage::CD;

// 0x3d3f98
MenuPausePage::MenuPausePage() : m_nTime(0)
{
    SetSuportsAds(false);
}

// 0x3d6d58
MenuPausePage::~MenuPausePage()
{
}

// 0x3d3ff0
void *MenuPausePage::InstantiateClass()
{
    return new MenuPausePage();
}

// 0x2b3c10
ClassDesc *MenuPausePage::GetCD()
{
    return CD;
}

// 0x363fe4
bool MenuPausePage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3546cc
bool MenuPausePage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fc330
void MenuPausePage::OnPageLoaded()
{
    m_nTime = 0;
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x3d54f8
int MenuPausePage::OnUpdate(long long ticks)
{
    m_nTime = m_nTime + ticks;
    return CustomMenuPage::OnUpdate(ticks);
}

// 0x2cab48: not at once, as the game may go on right away
bool MenuPausePage::IsSafeToShowAchievements()
{
    return 3500 < m_nTime;
}

// 0x3fbef0
void MenuPausePage::CreateMenu()
{
    SetBackgroundType(BACKGROUND_MENU, "PAUSE");
    AddSimpleMenuButton("pac-man", "RESUME", ACTION_BACK, 0, 0);
    AddSimpleMenuButton("options", "OPTIONS", ACTION_OPTIONS, 4, 1);
    AddSimpleMenuButton("my_profile", "MSA", ACTION_PROFILE, 2, 2);
    AddSimpleMenuButton("pac-man_death", "ABANDON_GAME", ACTION_ABANDON_GAME, 1, 3);
    AddSimpleMenuButton("strawberry", "HELP", ACTION_HELP, 7, 4);
    CalculateMenuLogoZone();
    Widget *zone = GetZoneMenuLogo();
    SetMenuLogo(PacManTEWindow::GetInstance()->GetPooledImageCustomSized(ResourcesPool::IMAGE_START_LOGO,
        zone->m_Layout.right - zone->m_Layout.left, zone->m_Layout.bottom - zone->m_Layout.top));
}

// 0x3d6fac
void MenuPausePage::DoAction(unsigned int action)
{
    PacManTEAPP *game = PacManTEWindow::GetInstance()->GetGameInstance();
    switch (action) {
    case ACTION_HELP:
        game->SetPage(new MenuHelpPage(), false);
        break;
    case ACTION_OPTIONS:
        game->SetPage(new MenuOptionsPage(), false);
        break;
    case ACTION_PROFILE:
        game->SetPage(new MenuMyProfilePage(), false);
        break;
    case ACTION_ABANDON_GAME:
        game->SetAndLoadModalPage(new MenuQuitGameConfirmPage());
        break;
    case ACTION_72:
    case ACTION_BACK:
        ResumeGame();
        break;
    }
}

// 0x3d2910: "ready" blinks for two seconds first
void MenuPausePage::ResumeGame()
{
    CBridge::GetInstance()->FromMenuResumeGame();
    PacManTEWindow::GetInstance()->GetGameInstance()->DoBackFromPage(this, false);
}
