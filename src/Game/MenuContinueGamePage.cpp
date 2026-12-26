// MenuContinueGamePage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuContinueGamePage.h"
#include "Game/CBridge.h"
#include "Game/GamePage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include <algorithm>

using NamcoWorks::Grin::LayeredWidget;
using NamcoWorks::Grin::Layers::ImageLayer;
using NamcoWorks::Grin::Layers::Layer;
using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Importers::ImageData;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuContinueGamePage::CD;

// 0x3db678
MenuContinueGamePage::MenuContinueGamePage()
{
}

// 0x3d6424
MenuContinueGamePage::~MenuContinueGamePage()
{
}

// 0x3db6fc
void *MenuContinueGamePage::InstantiateClass()
{
    return new MenuContinueGamePage();
}

// 0x2b3ad0
ClassDesc *MenuContinueGamePage::GetCD()
{
    return CD;
}

// 0x364380
bool MenuContinueGamePage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354aec
bool MenuContinueGamePage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fae8c
void MenuContinueGamePage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x3fa5b4: "yes" and "no" above the title's box, with the question over them. In a wide page the buttons are at the bottom right.
// (The game has a second kind of this page, which sells more lives.)
void MenuContinueGamePage::CreateMenu()
{
    SetBackgroundType(BACKGROUND_MENU, "CONTINUE");
    nwRectT<int> button = GetButtonSize();
    int height = (button.bottom - button.top + GetButtonDistance()) * 2;
    int distance = GetMenuItemsDistance();
    if (m_Layout.bottom - m_Layout.top < m_Layout.right - m_Layout.left) {
        Layer *border = GetBackgroundLayer("BORDER_CENTER_LEFT");
        Layer *top = GetBackgroundLayer("BORDER_TOP_CENTER_LEFT");
        Widget *zone = GetZoneButtons();
        int left = border->GetPosX() + border->GetWidth();
        int insideTop = top->GetPosY() + top->GetHeight();
        int bottom = GetBackgroundLayer("BORDER_BOTTOM_CENTER_LEFT")->GetPosY();
        int width = zone->m_Layout.right - zone->m_Layout.left;
        int x = GetBackgroundLayer("BORDER_CENTER_RIGHT")->GetPosX() - width;
        SetButtonsZone(x, bottom - height, width, height);
        SetMenuLogoZone(left, insideTop, x - distance - left, bottom - insideTop);
    } else {
        int width = button.right - button.left;
        int x = (m_Layout.right - m_Layout.left - width) / 2;
        int y = GetBackgroundLayer("BORDER_TITLE_TOP_LEFT")->GetPosY() - height;
        int logoY = GetBottomLogoLayer()->GetPosY() + distance;
        SetButtonsZone(x, y, width, height);
        SetMenuLogoZone(x, logoY, width, y - distance - logoY);
    }
    AddSimpleMenuButton("ghost_scared_white", "YES", ACTION_CONTINUE_GAME, 0, 0);
    AddSimpleMenuButton("ghost_scared_blue", "NO", ACTION_ABANDON_GAME, 2, 1);
    CreateCongratsArea(this, false);
}

// 0x3ebcc8, for this page and MenuGameWonPage: a picture in the logo's zone with a text below it; in a wide page this one's
// text is above the buttons instead. When the game is won there is a second text.
void MenuContinueGamePage::CreateCongratsArea(CustomMenuPage *page, bool won)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    LayeredWidget *zone = (LayeredWidget *)page->GetZoneMenuLogo();
    Widget *buttons = page->GetZoneButtons();
    int pageWidth = page->m_Layout.right - page->m_Layout.left;
    bool high = pageWidth < page->m_Layout.bottom - page->m_Layout.top;
    int width = zone->m_Layout.right - zone->m_Layout.left;
    int height = zone->m_Layout.bottom - zone->m_Layout.top;
    bool below = high || won;
    int textWidth = below ? width : buttons->m_Layout.right - buttons->m_Layout.left;
    nwRectT<int> letter(0, 0, 0, 0);
    window->GetPooledResourceFont(ResourcesPool::FONT_LARGE)->GetCharacterMetrics('O', &letter);
    int gap = letter.bottom - letter.top;

    nwRectT<int> line(0, 0, textWidth, 1);      // each text gets as high as it needs
    RichTextWidget *text = CreateStandardRichTextWidgetWithKey(String(won ? "CONGRATULATIOS" : "CONTINUE_GAME_FREE"), line,
        String(won && !high ? "BUTTON_TEXT_2X_SETTINGS" : "TOURNAMENT_NAME_TEXT_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
    int textHeight = text->m_Layout.bottom - text->m_Layout.top;
    RichTextWidget *second = nullptr;
    int textsHeight = textHeight;
    if (won) {
        second = CreateStandardRichTextWidgetWithKey(String("CONGRATULATIONS_CLASSIC_WON"), line, String("BUTTON_TEXT_SETTINGS"),
                                                     TextRenderer::TRHALLIGN_CENTER);
        textsHeight = textsHeight + second->m_Layout.bottom - second->m_Layout.top;
    }

    ImageData *image = window->GetPooledImage(ResourcesPool::IMAGE_CONGRATULATIONS);
    float room;
    if (high)
        room = (float)(height - textsHeight - (won ? gap : page->GetMenuItemsDistance())) * 0.8f;
    else
        room = won ? (float)(height - textsHeight - gap * 2) * 0.8f : (float)height * 0.4f;
    float scale = std::min((float)width * (high ? 0.8f : 1.0f) / (float)image->m_iWidth.m_iValue, room / (float)image->m_iHeight.m_iValue);
    int pictureWidth = (int)(scale * (float)image->m_iWidth.m_iValue);
    int pictureHeight = (int)(scale * (float)image->m_iHeight.m_iValue);
    ImageLayer *picture = zone->AddImageLayer("MENU_LOGO_LAYER", 0);
    picture->SetImageName(image->m_sSource.c_str());
    picture->SetTextureCoordinates(0, 0, image->m_iWidth.m_iValue, image->m_iHeight.m_iValue);
    picture->SetPaintMode(1);
    int pictureY = below ? (height - pictureHeight - textsHeight) / 3 : (height - pictureHeight) / 2;
    picture->SetLayout((width - pictureWidth) / 2, pictureY, pictureWidth, pictureHeight);
    int x = (pageWidth - textWidth) / 2;
    int y = zone->m_Layout.top + pictureY * 2 + pictureHeight;
    if (!below) {
        int top = page->GetBackgroundLayer("BORDER_TOP_CENTER_LEFT")->GetPosY();
        x = buttons->m_Layout.left;
        y = top + (buttons->m_Layout.top - top - textHeight) / 2;
    }
    text->SetPosition(x, y);
    text->SetParent(page->GetBackGround());
    if (second != nullptr) {
        second->SetPosition(x, y + textHeight + gap);
        second->SetParent(page->GetBackGround());
    }
}

// 0x3f33e4, with DoActionAfterTokensSpent (0x3d3118)
void MenuContinueGamePage::DoAction(unsigned int action)
{
    if (action == ACTION_CONTINUE_GAME) {
        PacManTEWindow::GetInstance()->GetGameInstance()->NavigateBackToPage(GamePage::CD, false);
        CBridge::GetInstance()->ContinueGame();
    } else if (action == ACTION_ABANDON_GAME || action == ACTION_BACK) {
        GamePage::DoGameResultsImmediateTransition();
    }
}
