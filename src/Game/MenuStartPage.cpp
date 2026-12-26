// MenuStartPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuStartPage.h"
#include "Game/GamePage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Mods/ModFolder.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuStartPage::CD;

// new: with mods all stages can be chosen, to try them
static int GetHighestLevel()
{
    return ModFolder::IsOpen() ? 255 : PacManTEWindow::DecodeValue(PacManTEWindow::GetInstance()->GetMaxUnlockedLevel());
}

// 0x3d76a4: the stage played last, or the highest one reached
MenuStartPage::MenuStartPage() : m_nLevel(1), m_pLevel(nullptr)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    int current = PacManTEWindow::DecodeValue(window->GetCurrentLevel());
    int highest = GetHighestLevel();
    m_nLevel = (current < highest ? current : highest) + 1;
}

// 0x3d77a0
MenuStartPage::~MenuStartPage()
{
}

// 0x3d775c
void *MenuStartPage::InstantiateClass()
{
    return new MenuStartPage();
}

// 0x2b3be8
ClassDesc *MenuStartPage::GetCD()
{
    return CD;
}

// 0x363e40
bool MenuStartPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3544ec
bool MenuStartPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fc934
void MenuStartPage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x3fc354. (Opened from a game that is going on, the game's page is without the stage.)
void MenuStartPage::CreateMenu()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    SetBackgroundType(BACKGROUND_MENU, "START_PACMAN");
    AddSimpleMenuButton("pac-man", "START_GAME", ACTION_START_GAME, 0, 0);
    AddOptionsMenuButton("apple", "DIFFICULTY",
        {{"EASY", ACTION_EASY}, {"NORMAL", ACTION_NORMAL}, {"ORIGINAL", ACTION_ORIGINAL}}, window->GetDifficultyMode(), 1, 1);
    m_pLevel = AddNumericMenuButton("orange", "LEVEL_SELECT", ACTION_LEVEL,
                                    GetHighestLevel() + 1, 2, 2);
    m_pLevel->SetCustomMenuButtonCurrentOption(m_nLevel);
    AddSimpleMenuButton("blinky", "BACK", ACTION_BACK, 3, 3);

    CalculateMenuLogoZone();
    Widget *zone = GetZoneMenuLogo();
    SetMenuLogo(window->GetPooledImageCustomSized(ResourcesPool::IMAGE_START_LOGO,
        zone->m_Layout.right - zone->m_Layout.left, zone->m_Layout.bottom - zone->m_Layout.top));
}

// 0x432cc0: the difficulty and the stage are kept as they are changed. Starting leads to the game.
void MenuStartPage::DoAction(unsigned int action)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    switch (action) {
    case ACTION_EASY:
    case ACTION_NORMAL:
    case ACTION_ORIGINAL:
        window->SetDifficultyMode((int)action - ACTION_EASY);
        break;
    case ACTION_LEVEL:
        m_nLevel = m_pLevel->m_nCurrentOption;
        window->SetCurrentLevel(PacManTEWindow::EncodeValue((unsigned short)(m_nLevel - 1)));
        break;
    case ACTION_START_GAME:
        window->SetCurrentLevel(PacManTEWindow::EncodeValue((unsigned short)(m_pLevel->m_nCurrentOption - 1)));
        window->SaveLastGameType();
        window->GetGameInstance()->SetPage(new GamePage(), false);
        break;
    case ACTION_BACK:
        window->GetGameInstance()->DoBackFromPage(this, false);
        break;
    }
}
