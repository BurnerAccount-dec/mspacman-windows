// MenuMyProfileHighscorePage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuMyProfileHighscorePage.h"
#include "Game/LeaderboardSpecific.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ColorLayer.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Text/TextManager.h"

using NamcoWorks::Grin::LayeredWidget;
using NamcoWorks::Grin::Layers::ColorLayer;
using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Text::TextManager;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuMyProfileHighscorePage::CD;

// 0x3d3cb8
MenuMyProfileHighscorePage::MenuMyProfileHighscorePage()
{
    SetSuportsAds(false);
}

// 0x3d6940
MenuMyProfileHighscorePage::~MenuMyProfileHighscorePage()
{
}

// 0x3d3d04
void *MenuMyProfileHighscorePage::InstantiateClass()
{
    return new MenuMyProfileHighscorePage();
}

// 0x2b3f98
ClassDesc *MenuMyProfileHighscorePage::GetCD()
{
    return CD;
}

// 0x364188
bool MenuMyProfileHighscorePage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3548ac
bool MenuMyProfileHighscorePage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x4006ec
void MenuMyProfileHighscorePage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x400148: the table is in the middle, seven lines high
void MenuMyProfileHighscorePage::CreateMenu()
{
    static const struct { const char *m_szName; int m_nBoard; } rows[] = {{"ORIGINAL", 2}, {"NORMAL", 1}, {"EASY", 0}};
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    SetBackgroundType(BACKGROUND_TABLE, "PROFILE_HIGHSCORE");
    int width = m_pButtonsArea->m_Layout.right - m_pButtonsArea->m_Layout.left;
    int height = m_pButtonsArea->m_Layout.bottom - m_pButtonsArea->m_Layout.top;
    int columnWidth = (int)((float)width * 0.9f * 0.5f);
    int fontHeight = window->GetPooledResourceFont(ResourcesPool::FONT_LARGE)->GetFontHeight();
    int line = fontHeight + fontHeight / 10 * 2;
    int x = (width - columnWidth * 2) / 2;
    int y = (height - line * 7) / 2;
    AddTableRow(m_pButtonsArea, "DIFFICULTY", *TextManager::m_pKernelModuleInst->GetString(String("SCORE")), x, y, columnWidth, line, true);
    for (int i = 0; i < 3; i++) {
        String score((int)LeaderboardSpecific::m_pKernelModuleInst->GetHighScore(rows[i].m_nBoard));
        AddTableRow(m_pButtonsList, rows[i].m_szName, StringUTF8(score.c_str()), x, y + (i + 1) * line * 2, columnWidth, line * 2, false);
    }
    AddSimpleMenuButton("blinky", "BACK", ACTION_BACK, 0, 0);
    Widget *zone = GetZoneMenuLogo();
    SetMenuLogo(window->GetPooledImageCustomSized(ResourcesPool::IMAGE_OPTIONS_LOGO, zone->m_Layout.right - zone->m_Layout.left,
        zone->m_Layout.bottom - zone->m_Layout.top));
}

// 0x3fec80, with AddTableRowWidgets (0x3b915c): the first column's text at its left, the second's at its right. The names of the
// columns have a line below them.
void MenuMyProfileHighscorePage::AddTableRow(Widget *parent, const char *name, const StringUTF8 &value, int x, int y, int columnWidth,
                                             int height, bool header)
{
    int before = header ? columnWidth / 2 : 0;      // room for a longer name of the second column
    const String settings("BUTTON_TEXT_SETTINGS");
    RichTextWidget *left = CreateStandardRichTextWidgetWithKey(String(name), nwRectT<int>(x, y, columnWidth, height), settings,
                                                               TextRenderer::TRHALLIGN_LEFT);
    left->SetParent(parent);
    RichTextWidget *right = CreateStandardRichTextWidgetWithValue(value, nwRectT<int>(x + columnWidth - before, y, columnWidth + before, height),
                                                                  settings, TextRenderer::TRHALLIGN_RIGHT);
    right->SetParent(parent);
    if (!header) {
        if (parent->m_Layout.bottom - parent->m_Layout.top < y + height)    // more to scroll to
            parent->SetSize(parent->m_Layout.right - parent->m_Layout.left, y + height);
        return;
    }
    LayeredWidget *line = new LayeredWidget("LayeredWidget");
    line->SetParent(parent);
    line->SetPosition(x, y + height);
    line->SetSize(columnWidth * 2, 1);
    ColorLayer *color = new ColorLayer(Color(Color::ORANGE));
    line->AddLayer(color, 0);
    color->SetPos(0, 0);
    color->SetSize(columnWidth * 2, 1);
}

// 0x3d1ff4
void MenuMyProfileHighscorePage::DoAction(unsigned int action)
{
    if (action == ACTION_BACK)
        PacManTEWindow::GetInstance()->GetGameInstance()->DoBackFromPage(this, false);
}
