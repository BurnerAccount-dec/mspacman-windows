// MenuGameWonPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuGameWonPage.h"
#include "Game/GamePage.h"
#include "Game/MenuContinueGamePage.h"
#include "NamcoWorks/Grin/Layers/Layer.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

using NamcoWorks::Grin::Layers::Layer;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuGameWonPage::CD;

// 0x3d3b98
MenuGameWonPage::MenuGameWonPage()
{
}

// 0x3d64b8
MenuGameWonPage::~MenuGameWonPage()
{
}

// 0x3d3be4
void *MenuGameWonPage::InstantiateClass()
{
    return new MenuGameWonPage();
}

// 0x2b3af8
ClassDesc *MenuGameWonPage::GetCD()
{
    return CD;
}

// 0x36432c
bool MenuGameWonPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354a8c
bool MenuGameWonPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fa278
void MenuGameWonPage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x3f9f8c: one button at the bottom, and the congratulations above it
void MenuGameWonPage::CreateMenu()
{
    SetBackgroundType(BACKGROUND_PLAIN);
    Layer *border = GetBackgroundLayer("BORDER_CENTER_LEFT");
    Layer *top = GetBackgroundLayer("BORDER_TOP_CENTER_LEFT");
    nwRectT<int> button = GetButtonSize();
    int width = m_Layout.right - m_Layout.left;
    int inside = border->GetPosX() + border->GetWidth();
    int buttonWidth = (button.right - button.left) * 2 / 3;
    int buttonHeight = button.bottom - button.top + GetButtonDistance();
    int buttonTop = GetBackgroundLayer("BORDER_BOTTOM_CENTER_LEFT")->GetPosY() - buttonHeight;
    int y = top->GetPosY() + top->GetHeight() + GetMenuItemsDistance();
    SetButtonsZone((width - buttonWidth) / 2, buttonTop, buttonWidth, buttonHeight);
    SetMenuLogoZone(inside, y, width - inside * 2, buttonTop - GetMenuItemsDistance() - y);
    MenuContinueGamePage::CreateCongratsArea(this, true);
    AddSimpleMenuButton("blinky", "DONE", ACTION_ABANDON_GAME, 0, 0);
}

// 0x3f34f8
void MenuGameWonPage::DoAction(unsigned int action)
{
    if (action == ACTION_ABANDON_GAME || action == ACTION_BACK)
        GamePage::DoGameResultsImmediateTransition();
}
