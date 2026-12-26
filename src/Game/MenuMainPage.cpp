// MenuMainPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuMainPage.h"
#include "Game/AttractPresentationPage.h"
#include "Game/MenuHelpPage.h"
#include "Game/MenuMyProfilePage.h"
#include "Game/MenuOptionsPage.h"
#include "Game/MenuQuitAppConfirmPage.h"
#include "Game/MenuStartPage.h"
#include "Game/MenuTutorialPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorksApi::Types::String;

ClassDesc *MenuMainPage::CD;

// 0x3d42d0
MenuMainPage::MenuMainPage() : m_nTime(0)
{
}

// 0x3d6858
MenuMainPage::~MenuMainPage()
{
}

// 0x3d428c
void *MenuMainPage::InstantiateClass()
{
    return new MenuMainPage();
}

// 0x2b3b70
ClassDesc *MenuMainPage::GetCD()
{
    return CD;
}

// 0x364230
bool MenuMainPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35496c
bool MenuMainPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x422994
void MenuMainPage::OnPageLoaded()
{
    m_nTime = 0;
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x403608: the buttons, and a cherry in the space they leave. Once a player has bought mazes, the game has a button to
// the last one played there instead; that comes with the mazes.
void MenuMainPage::CreateMenu()
{
    SetBackgroundType(BACKGROUND_MENU, "MAIN_MENU");
    AddSimpleMenuButton("pac-man", "START_PACMAN", ACTION_PLAY, 0, 0);
    AddSimpleMenuButton("options", "OPTIONS", ACTION_OPTIONS, 4, 1);
    AddSimpleMenuButton("my_profile", "MSA", ACTION_PROFILE, 2, 2);
    AddSimpleMenuButton("orange", "HELP", ACTION_HELP, 8, 3);
    if (m_Layout.bottom - m_Layout.top == m_Layout.right - m_Layout.left)
        return;
    CalculateMenuLogoZone();
    Widget *zone = GetZoneMenuLogo();
    SetMenuLogo(PacManTEWindow::GetInstance()->GetPooledImageCustomSized(ResourcesPool::IMAGE_MENU_LOGO,
        zone->m_Layout.right - zone->m_Layout.left, zone->m_Layout.bottom - zone->m_Layout.top));
}

// 0x3d56fc: after 25 seconds the game shows the page about its features
int MenuMainPage::OnUpdate(long long ticks)
{
    CustomMenuPage::OnUpdate(ticks);
    if (ticks < 250) {
        m_nTime = m_nTime + ticks;
        if (25000 < m_nTime) {
            m_nTime = 0;
            DoAction(ACTION_ATTRACT);
        }
    }
    return 0;
}

// 0x2ebe40
bool MenuMainPage::OnTouch(TouchOutputEvent *event)
{
    if ((unsigned short)event->m_eType < 3)
        m_nTime = 0;
    return CustomMenuPage::OnTouch(event);
}

// 0x4326fc: each button leads to a page of its own. Before the first game, playing leads to how it is played. Back asks whether to end the game.
void MenuMainPage::DoAction(unsigned int action)
{
    m_nTime = 0;
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    PacManTEAPP *game = window->GetGameInstance();
    if (action == ACTION_PLAY) {
        window->SetLastPlayedEmbeddedID(0);
        window->SetCurrentGameMode(GAME_MODE_CLASSIC);
        window->SetLastTournamentPlayType(-1);
        if (window->GetClassicTutorialShown()) {
            game->SetPage(new MenuStartPage(), false);
        } else {
            window->SaveLastGameType();
            game->SetPage(new MenuTutorialPage(), false);
        }
    } else if (action == ACTION_OPTIONS)
        game->SetPage(new MenuOptionsPage(), false);
    else if (action == ACTION_PROFILE)
        game->SetPage(new MenuMyProfilePage(), false);
    else if (action == ACTION_HELP)
        game->SetPage(new MenuHelpPage(), false);
    else if (action == ACTION_ATTRACT)
        game->SetPage(new AttractPresentationPage(), false);
    else if (action == ACTION_BACK)
        game->SetAndLoadModalPage(new MenuQuitAppConfirmPage());
}
