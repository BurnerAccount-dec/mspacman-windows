// MenuMyProfileAchievementsPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuMyProfileAchievementsPage.h"
#include "Game/Achievements.h"
#include "Game/CustomMenuButton.h"
#include "Game/CustomMenuScrollableContainer.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include <algorithm>

using NamcoWorks::Grin::LayeredWidget;
using NamcoWorks::Grin::Layers::ImageLayer;
using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Text::TextManager;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;

ClassDesc *MenuMyProfileAchievementsPage::CD;

// 0x3d4338
MenuMyProfileAchievementsPage::MenuMyProfileAchievementsPage() : m_nScrollSpeed(0)
{
}

// 0x3d8c84
MenuMyProfileAchievementsPage::~MenuMyProfileAchievementsPage()
{
}

// 0x3d43bc
void *MenuMyProfileAchievementsPage::InstantiateClass()
{
    return new MenuMyProfileAchievementsPage();
}

// 0x2b3fe8
ClassDesc *MenuMyProfileAchievementsPage::GetCD()
{
    return CD;
}

// 0x3641dc
bool MenuMyProfileAchievementsPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35490c
bool MenuMyProfileAchievementsPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fa55c
void MenuMyProfileAchievementsPage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
    m_bTextSelected = true;
    m_bTextHeld = false;
    HighlightFocusedArea();
}

// 0x3fa3ec: the button is the second one, as if the list was the first
void MenuMyProfileAchievementsPage::CreateMenu()
{
    SetBackgroundType(BACKGROUND_TABLE, "PROFILE_ACHIEVEMENTS");
    AddAchievements();
    m_nCurrentButton = 1;
    m_nButtons = m_nButtons + 1;
    AddSimpleMenuButton("blinky", "BACK", ACTION_BACK, 1, 1);
    Widget *zone = GetZoneMenuLogo();
    SetMenuLogo(PacManTEWindow::GetInstance()->GetPooledImageCustomSized(ResourcesPool::IMAGE_OPTIONS_LOGO,
        zone->m_Layout.right - zone->m_Layout.left, zone->m_Layout.bottom - zone->m_Layout.top));
}

// 0x3ee7b0, with AddSimpleAchievementWidget (0x3dce6c), SetAchievementWidgetSize (0x38fa3c), CalculateMaxTextsHeight (0x3ee160) and
// AddAchievementText (0x3edbd0): each in a box, with its picture and both texts beside that. All are as high as the highest.
void MenuMyProfileAchievementsPage::AddAchievements()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    Achievements *achievements = Achievements::m_pKernelModuleInst;
    MomongaSprite *icons = window->GetPooledSprite(ResourcesPool::SPRITE_ACHIEVEMENT_ICONS);
    int locked = icons->GetModuleByName("LOCKED");
    int iconWidth = icons->m_pModuleWidth[locked];
    int iconHeight = icons->m_pModuleHeight[locked];
    int margin = iconHeight / 7;
    int width = m_pButtonsArea->m_Layout.right - m_pButtonsArea->m_Layout.left - CustomMenuTextAppearance::GetCustomScrollBarSize();
    int textX = margin * 2 + iconWidth;
    const nwRectT<int> line(textX, 0, width - textX - margin, 1);     // each text gets as high as it needs

    struct Row { RichTextWidget *m_pName, *m_pDescription; int m_nTextsHeight; } rows[Achievements::COUNT];
    int height = iconHeight + margin * 2;
    for (int id = 0; id < Achievements::COUNT; id++) {
        StringUTF8 name = achievements->IsCompleted(id) ? Achievements::GetAchievementName(id)
                                                        : *TextManager::m_pKernelModuleInst->GetString(String("ACHIEVEMENT_LOCKED"));
        Row &row = rows[id];
        row.m_pName = CreateStandardRichTextWidgetWithValue(name, line, String("HELP_YELLOW_TEXT_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
        row.m_pDescription = CreateStandardRichTextWidgetWithValue(Achievements::GetAchievementDescription(id), line, String("HELP_TEXT_SETTINGS"),
                                                                   TextRenderer::TRHALLIGN_CENTER);
        row.m_nTextsHeight = row.m_pName->m_Layout.bottom - row.m_pName->m_Layout.top + row.m_pDescription->m_Layout.bottom -
                             row.m_pDescription->m_Layout.top;
        height = std::max(height, row.m_nTextsHeight + margin * 2);
    }

    int distance = GetModifiedButtonDistance(height);
    for (int id = 0; id < Achievements::COUNT; id++) {
        const Row &row = rows[id];
        LayeredWidget *box = new LayeredWidget("LayeredWidget");
        box->SetReceiveInput(false);
        box->SetLayout(0, (height + distance) * id, width, height);
        AddNineGridImageLayer(window->GetPooledSprite(ResourcesPool::SPRITE_ACHIEVEMENT_BORDER), box, width, height);
        ImageLayer *icon = AddImageLayerToWidget(box, icons, achievements->IsCompleted(id) ? Achievements::GetAchievementIconName(id) : "LOCKED");
        icon->SetPos(margin, (height - iconHeight) / 2);
        int y = (height - row.m_nTextsHeight) / 2;
        row.m_pName->SetPosition(textX, y);
        row.m_pDescription->SetPosition(textX, y + row.m_pName->m_Layout.bottom - row.m_pName->m_Layout.top);
        row.m_pName->SetReceiveInput(false);
        row.m_pDescription->SetReceiveInput(false);
        row.m_pName->SetParent(box);
        row.m_pDescription->SetParent(box);
        box->SetParent(m_pButtonsList);
    }
    m_pButtonsList->SetSize(m_pButtonsArea->m_Layout.right - m_pButtonsArea->m_Layout.left, (height + distance) * Achievements::COUNT - distance);
    m_nScrollSpeed = height / 2;
}

// 0x3dcd4c: between two boxes, so that they are as far apart as the buttons of a menu; less when six fit then
int MenuMyProfileAchievementsPage::GetModifiedButtonDistance(int height)
{
    nwRectT<int> button = GetButtonSize();
    int distance = std::max(0, GetButtonDistance() + button.bottom - button.top - height);
    int excess = distance * 5 + height * 6 - (m_pButtonsArea->m_Layout.bottom - m_pButtonsArea->m_Layout.top);
    return 0 < excess ? std::max(0, distance - excess / 5 - 1) : distance;
}

// 0x3e190c
void MenuMyProfileAchievementsPage::ProcessInputEvent(int input)
{
    ProcessInputEventInScrollingPage(input, m_nScrollSpeed);
    HighlightFocusedArea();
}

// 0x2b4614
void MenuMyProfileAchievementsPage::ScrollUsingInput(int amount)
{
    m_pButtonsList->RefreshScrollArea();
    m_pButtonsList->ScrollManual(0.0f, (float)amount, true);
}

// 0x38ffcc: as MenuHelpPage's
void MenuMyProfileAchievementsPage::HighlightFocusedArea()
{
    if (m_pTextGradient == nullptr)
        return;
    unsigned int colour = m_bTextHeld ? 0xffff80ff : m_bTextSelected ? 0x80ff80ff : 0xcc6a0028;
    m_pTextGradient->SetColor(Color((int)colour));
}

// 0x3d1fb8
void MenuMyProfileAchievementsPage::DoAction(unsigned int action)
{
    if (action == ACTION_BACK)
        PacManTEWindow::GetInstance()->GetGameInstance()->DoBackFromPage(this, false);
}
