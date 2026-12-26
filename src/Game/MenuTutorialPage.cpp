// MenuTutorialPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuTutorialPage.h"
#include "Game/GamePage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuTutorialPage::CD;

// 0x3d4120. (The game's also has a page for tournaments, chosen by a number.)
MenuTutorialPage::MenuTutorialPage() : m_nScrollSpeed(0)
{
}

// 0x3d7980
MenuTutorialPage::~MenuTutorialPage()
{
}

// 0x3d40dc
void *MenuTutorialPage::InstantiateClass()
{
    return new MenuTutorialPage();
}

// 0x2b3d90
ClassDesc *MenuTutorialPage::GetCD()
{
    return CD;
}

// 0x363d98
bool MenuTutorialPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35442c
bool MenuTutorialPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fcb08: once seen, it does not come again
void MenuTutorialPage::OnPageLoaded()
{
    CreateMenu();
    PacManTEWindow::GetInstance()->SetClassicTutorialShown(true);
    CustomMenuPage::OnPageLoaded();
    m_bTextHeld = false;
    HighlightFocusedArea();
}

// 0x3fc954: the text is selected first; the button is the second one, as if the text was the first
void MenuTutorialPage::CreateMenu()
{
    SetBackgroundType(BACKGROUND_TEXT, "TUTORIAL");
    SetCustomMenuText("TUTORIAL_CLASSIC");
    m_bTextSelected = true;
    m_nCurrentButton = 1;
    m_nButtons = m_nButtons + 1;
    m_nScrollSpeed = (int)((float)(m_Layout.bottom - m_Layout.top) / 480.0f * 8.0f);
    AddSimpleMenuButton("pac-man", "START_GAME", ACTION_CONTINUE, 1, 1);
}

// 0x3e193c
void MenuTutorialPage::ProcessInputEvent(int input)
{
    ProcessInputEventInScrollingPage(input, m_nScrollSpeed);
    HighlightFocusedArea();
}

// 0x432ecc: going on leads to the game
void MenuTutorialPage::DoAction(unsigned int action)
{
    PacManTEAPP *game = PacManTEWindow::GetInstance()->GetGameInstance();
    if (action == ACTION_CONTINUE)
        game->SetPage(new GamePage(), false);
    else if (action == ACTION_BACK)
        game->DoBackFromPage(this, false);
}
