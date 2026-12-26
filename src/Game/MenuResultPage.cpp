// MenuResultPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuResultPage.h"
#include "Game/Achievements.h"
#include "Game/CustomMenuScrollableContainer.h"
#include "Game/GamePage.h"
#include "Game/GradientLayer.h"
#include "Game/LeaderboardSpecific.h"
#include "Game/MenuMainPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include <algorithm>

using NamcoWorks::Grin::LayeredWidget;
using NamcoWorks::Grin::Layers::ImageLayer;
using NamcoWorks::Grin::Layers::Layer;
using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Importers::Font;
using NamcoWorks::System::Importers::ImageData;
using NamcoWorks::System::Text::TextManager;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuResultPage::CD;

// 0x3d7508
MenuResultPage::MenuResultPage(int score, bool best) : m_nScore(score), m_bBest(best)
{
}

// 0x3d75d4
MenuResultPage::~MenuResultPage()
{
}

// 0x3d74c4
void *MenuResultPage::InstantiateClass()
{
    return new MenuResultPage(0, false);
}

// 0x2b3d68
ClassDesc *MenuResultPage::GetCD()
{
    return CD;
}

// 0x363e94
bool MenuResultPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35454c
bool MenuResultPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x401a54
void MenuResultPage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x40070c: the buttons are above the title's box, with the scores and then the picture over them. In a wide page the buttons
// are at the bottom right, below the picture, and the scores between the logo and the box. New achievements are
// listed in place of the picture.
void MenuResultPage::CreateMenu()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    SetBackgroundType(BACKGROUND_RESULTS, "RESULTS");
    bool wide = m_Layout.bottom - m_Layout.top < m_Layout.right - m_Layout.left;
    Layer *border = GetBackgroundLayer("BORDER_CENTER_LEFT");
    Layer *logo = GetBackgroundLayer("MENU_GAME_TITLE_LOGO");
    Layer *boxRight = GetBackgroundLayer("BORDER_TITLE_BOTTOM_RIGHT");
    int left = border->GetPosX() + border->GetWidth();
    int x = wide ? boxRight->GetPosX() + boxRight->GetWidth() : left;
    int width = GetBackgroundLayer("BORDER_CENTER_RIGHT")->GetPosX() - x;
    int boxTop = GetBackgroundLayer("BORDER_TITLE_TOP_CENTER")->GetPosY();
    int logoBottom = logo->GetPosY() + logo->GetHeight();

    nwRectT<int> button = GetButtonSize();
    int buttonsHeight = (button.bottom - button.top) * 2 + GetButtonDistance();
    int buttonsTop = (wide ? GetBackgroundLayer("BORDER_BOTTOM_CENTER_RIGHT")->GetPosY() : boxTop) - buttonsHeight;
    SetButtonsZone(x, buttonsTop, width, buttonsHeight);

    Font *large = window->GetPooledResourceFont(ResourcesPool::FONT_LARGE);
    nwRectT<int> letter(0, 0, 0, 0);
    large->GetCharacterMetrics('O', &letter);
    int gap = letter.bottom - letter.top;
    int line = window->GetPooledResourceFont(ResourcesPool::FONT_HELP)->GetFontHeight();
    int tableHeight = line / 2 * 2 + line * (m_bBest ? 1 : 2);
    int tableWidth = wide ? x - left : (int)((float)width * 0.8f);
    int tableX = wide ? left : x + (width - tableWidth) / 2;
    int tableY = wide ? logoBottom + (boxTop - logoBottom - tableHeight) / 2 : buttonsTop - gap - tableHeight;
    AddScores(tableX, tableY, tableWidth, tableHeight, line);

    AddSimpleMenuButton("pac-man", "RETRY", ACTION_RETRY, 3, 0);
    AddSimpleMenuButton("blinky", "MAIN_MENU", ACTION_MAIN_MENU, 2, 1);

    Layer *top = GetBackgroundLayer("BORDER_TOP_CENTER_LEFT");
    int pictureY = (wide ? top->GetPosY() + top->GetHeight() : logoBottom) + large->GetFontHeight() * 3 / 2;
    int pictureHeight = (wide ? buttonsTop : tableY) - pictureY - gap;
    int pictureWidth = (int)((float)width * 0.9f);
    std::vector<int> achievements = Achievements::m_pKernelModuleInst->GetNewAchievements();
    if (!achievements.empty()) {
        AddNewAchievements(achievements, x + (width - pictureWidth) / 2, pictureY, pictureWidth, pictureHeight);
        return;
    }
    ImageData *image = window->GetPooledImage(ResourcesPool::IMAGE_CONGRATULATIONS);
    ImageLayer *picture = ((LayeredWidget *)GetBackGround())->AddImageLayer("image", 0);
    picture->SetImageName(image->m_sSource.c_str());
    picture->SetTextureCoordinates(0, 0, image->m_iWidth.m_iValue, image->m_iHeight.m_iValue);
    picture->SetPaintMode(1);
    picture->SetSize(pictureWidth, (int)((float)pictureHeight * (wide ? 0.8f : 1.0f)));
    picture->SetPos(x + (width - pictureWidth) / 2, pictureY + (pictureHeight - picture->GetHeight()) / 2);
}

// part of 0x40070c: a title, and below it, on blue, their names; they scroll when there are too many
void MenuResultPage::AddNewAchievements(const std::vector<int> &achievements, int x, int y, int width, int height)
{
    LayeredWidget *box = new LayeredWidget("LayeredWidget");
    box->SetLayout(x, y, width, height);
    box->SetParent(GetBackGround());
    RichTextWidget *title = CreateStandardRichTextWidgetWithKey(String("PROFILE_ACHIEVEMENTS"), nwRectT<int>(0, 0, width, 1),
                                                                String("BUTTON_TEXT_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
    title->SetParent(box);
    int top = title->m_Layout.bottom + PacManTEWindow::GetInstance()->GetPooledResourceFont(ResourcesPool::FONT_HELP)->GetFontHeight() / 2;
    GradientLayer *blue = new GradientLayer(Color(0x00052082), Color(0x00052082), Color((int)0xff052082), Color((int)0xff052082));
    blue->SetPos(0, top);
    blue->SetSize(width, height - top);
    box->AddLayer(blue, 0);

    Widget *area = new Widget("Widget");
    area->SetLayout(0, top, width, height - top);
    area->SetParent(box);
    Widget *list = new CustomMenuScrollableContainer();
    list->SetScrollElasticity(30, 30);
    list->SetParent(area);
    int bottom = 0;
    for (int id : achievements) {
        RichTextWidget *name = CreateStandardRichTextWidgetWithValue(Achievements::GetAchievementName(id), nwRectT<int>(0, bottom, width, 1),
                                                                     String("HELP_YELLOW_TEXT_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
        name->SetParent(list);
        bottom = name->m_Layout.bottom;
    }
    list->SetLayout(0, 0, width, std::max(bottom, height - top));
}

// part of 0x40070c: the best score and, when this game's is not the best, this game's, in a frame
void MenuResultPage::AddScores(int x, int y, int width, int height, int line)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    LayeredWidget *table = new LayeredWidget("LayeredWidget");
    table->SetSize(width, height);
    table->SetPosition(x, y);
    table->SetParent(GetBackGround());
    LayeredWidget *frame = new LayeredWidget("LayeredWidget");
    frame->SetParent(table);
    frame->SetReceiveInput(false);
    frame->SetLayout(0, 0, width, height);
    AddNineGridImageLayer(window->GetPooledSprite(ResourcesPool::SPRITE_TABLE_BORDER), frame, width, height);

    const StringUTF8 names[] = {*TextManager::m_pKernelModuleInst->GetString(String("HIGHSCORE")),
                                *TextManager::m_pKernelModuleInst->GetString(String("RESULTS_SCORE"))};
    int board = window->m_SaveData.m_uLastGameType;
    int best = board < LeaderboardSpecific::BOARDS ? (int)LeaderboardSpecific::m_pKernelModuleInst->GetHighScore(board) : m_nScore;
    const StringUTF8 scores[] = {StringUTF8(String(best).c_str()), StringUTF8(String(m_nScore).c_str())};
    TextRenderer renderer(window->GetPooledResourceFont(ResourcesPool::FONT_HELP), 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
    int nameWidth = std::max(renderer.GetTextLength(names[0].c_str()), renderer.GetTextLength(names[1].c_str()));
    int scoreWidth = std::max(renderer.GetTextLength(scores[0].c_str()), renderer.GetTextLength(scores[1].c_str()));
    for (int i = 0; i < (m_bBest ? 1 : 2); i++)
        AddTableRow(table, names[i], scores[i], line / 2 + line * i, nameWidth, scoreWidth);
}

// 0x3eb7ac: the names end, and the scores begin, at the same place in each row, with a letter's width between them
void MenuResultPage::AddTableRow(LayeredWidget *table, const StringUTF8 &name, const StringUTF8 &score, int y, int nameWidth, int scoreWidth)
{
    const String settings("HELP_YELLOW_TEXT_SETTINGS");
    nwRectT<int> letter(0, 0, 0, 0);
    PacManTEWindow::GetInstance()->GetPooledResourceFont(ResourcesPool::FONT_HELP)->GetCharacterMetrics('O', &letter);
    int width = table->m_Layout.right - table->m_Layout.left;
    int height = letter.bottom - letter.top;
    int gap = std::min(letter.right - letter.left, width - nameWidth - scoreWidth);
    int nameEnd = nameWidth + (width - nameWidth - gap - scoreWidth) / 2;
    CreateStandardRichTextWidgetWithValue(name, nwRectT<int>(0, y, nameEnd, height), settings, TextRenderer::TRHALLIGN_RIGHT)->SetParent(table);
    CreateStandardRichTextWidgetWithValue(score, nwRectT<int>(nameEnd + gap, y, width - nameEnd - gap, height), settings,
                                          TextRenderer::TRHALLIGN_LEFT)->SetParent(table);
}

// 0x432af0, with DoExitAction (0x3d3394): a new game from the same stage, or the main menu. (The game's can also share the
// score.)
void MenuResultPage::DoAction(unsigned int action)
{
    PacManTEAPP *game = PacManTEWindow::GetInstance()->GetGameInstance();
    if (action == ACTION_RETRY || action == ACTION_MAIN_MENU || action == ACTION_BACK)
        Achievements::m_pKernelModuleInst->ClearNewAchievements();
    if (action == ACTION_RETRY)
        game->NavigateBackToPageAndSetNewPage(MenuMainPage::CD, new GamePage(), false);
    else if (action == ACTION_MAIN_MENU || action == ACTION_BACK)
        game->NavigateBackToPage(MenuMainPage::CD, false);
}
