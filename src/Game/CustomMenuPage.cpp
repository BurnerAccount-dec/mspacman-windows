// CustomMenuPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CustomMenuPage.h"
#include "Game/CustomMenuButton.h"
#include "Game/CustomMenuScrollableContainer.h"
#include "Game/CustomScrollableText.h"
#include "Game/GradientLayer.h"
#include "Game/LogoPage.h"
#include "Game/MenuHelpPage.h"
#include "Game/MenuTutorialPage.h"
#include "Game/MenuMainPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/TitlePage.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/DynamicLayout.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ColorLayer.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Standard/Button.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include "Platform/JavaBridge.h"
#include <algorithm>
#include <cmath>

using NamcoWorks::Application::Page;
using NamcoWorks::Grin::Desktop;
using NamcoWorks::Grin::DynamicLayout;
using NamcoWorks::Grin::LayeredWidget;
using NamcoWorks::Grin::Widget;
using NamcoWorks::Grin::Layers::ColorLayer;
using NamcoWorks::Grin::Layers::ImageLayer;
using NamcoWorks::Grin::Layers::Layer;
using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::System::Configuration::DeviceProfile;
using NamcoWorks::System::Importers::Font;
using NamcoWorks::System::Importers::ImageData;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Reflection::nwObject;
using NamcoWorks::System::Text::TextManager;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
namespace Features = NamcoWorks::Grin::Features;

ClassDesc *CustomMenuPage::CD;

// 0x3d36d4
CustomMenuPage::CustomMenuPage()
    : Page("Page"), m_bSupportsAnimations(true), m_bSupportsAds(true), m_nColumns(0), m_eBackground(0), m_LogoColor(Color::WHITE),
      m_nLogoTime(0), m_nCurrentButton(0), m_nCurrentButtonId(0), m_ButtonsById(6), m_Buttons(6), m_bTrackballReady(true),
      m_nTrackballTime(0), m_bBackPressed(false), m_bTextSelected(false), m_bTextHeld(false), m_bResizing(false)
{
    ForgetWidgets();
    SetBkgColor(Color::BLUE);
}

// 0x3d44c4: when the last modal page closes, the page under it shows its button again
CustomMenuPage::~CustomMenuPage()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    if (window == nullptr || !IsModal() || Desktop::m_pInstance->GetModalWidget() != nullptr)
        return;
    CustomMenuPage *page = (CustomMenuPage *)window->GetGameInstance()->m_pCurrentPage;
    if (!window->WasTouchLastInput() && 0 < m_nButtons)
        page->SetCurrentButtonFocused(true);
}

// 0x3d3b54
void *CustomMenuPage::InstantiateClass()
{
    return new CustomMenuPage();
}

// 0x2b39d0
ClassDesc *CustomMenuPage::GetCD()
{
    return CD;
}

// 0x3647b8
bool CustomMenuPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354eac
bool CustomMenuPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2ba550: the desktop finds the input interfaces with it, and casts what it gets back to them
nwObject *CustomMenuPage::DynamicCast(ClassDesc *desc)
{
    if (desc == Features::SupportsKeyInput::CD)
        return (nwObject *)(void *)(Features::SupportsKeyInput *)this;
    if (desc == Features::SupportsTrackBallInput::CD)
        return (nwObject *)(void *)(Features::SupportsTrackBallInput *)this;
    if (desc == Features::SupportsAccelerometerInput::CD)
        return (nwObject *)(void *)(Features::SupportsAccelerometerInput *)this;
    return IsKindOf(desc) ? this : nullptr;
}

// ---------------------------------------------------------------- loading and updating

// 0x35b4d4: takes the keys, unless a modal page has them, and shows the button chosen when the page was last left
void CustomMenuPage::OnPageLoaded()
{
    if (PacManTEWindow::GetInstance() == nullptr)
        return;
    if (0 < m_nButtons) {
        if (m_nCurrentButton == 0 && m_nCurrentButtonId == 0)
            ChangeCurrentMenuOptionId();
        ChangeCurrentMenuOption();
    }
    m_bCanReceiveFocus = true;
    if (IsModal() || Desktop::m_pInstance->GetModalWidget() == nullptr) {
        Desktop::m_pInstance->SetFocus(this);
        if (0 < m_nButtons) {
            if (m_ButtonsById[m_nCurrentButtonId] != nullptr)
                m_ButtonsById[m_nCurrentButtonId]->SetButtonFocused(true);
            PacManTEWindow::GetInstance()->SetWasTouchLastInput(false);
        }
    }
}

// no function of its own in the game
void CustomMenuPage::ForgetWidgets()
{
    m_pBackground = nullptr;
    m_pZoneTopLeft = m_pZoneTopCenter = m_pZoneTopRight = nullptr;
    m_pZoneVCenterLeft = m_pZoneVHCenter = m_pZoneVCenterRight = nullptr;
    m_pZoneBottomLeft = m_pZoneBottomCenter = m_pZoneBottomRight = nullptr;
    m_pZoneButtons = m_pZoneText = m_pZoneMenuLogo = nullptr;
    m_pTitle = m_pTitleShadow = nullptr;
    m_pButtonsList = m_pButtonsArea = nullptr;
    m_pTextGradient = nullptr;
    m_pScrollableText = nullptr;
    m_nButtons = 0;
    for (int i = 0; i < m_ButtonsById.Count(); i++)
        m_ButtonsById[i] = nullptr;
    for (int i = 0; i < m_Buttons.Count(); i++)
        m_Buttons[i] = nullptr;
}

// 0x2b4508: the page's children are about to be deleted
void CustomMenuPage::OnPageUnloaded()
{
    ForgetWidgets();
}

// 0x3d5064: the menu logo appears in a second, and the current button is shown so again once it was let go (on a page
// of text that can be selected instead)
int CustomMenuPage::OnUpdate(long long ticks)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    bool connected = window->IsConnectedToNetwork();
    if (window->m_bConnected != connected) {
        RefreshPageDisabledButtons();
        window->m_bConnected = connected;
    }
    m_bBackPressed = false;
    if (!m_bTrackballReady) {
        m_nTrackballTime = m_nTrackballTime + ticks;
        if (500 <= m_nTrackballTime) {
            m_nTrackballTime = 0;
            m_bTrackballReady = true;
        }
    }
    Layer *logo = m_pZoneMenuLogo != nullptr ? m_pZoneMenuLogo->GetLayer("MENU_LOGO_LAYER", 0) : nullptr;
    if (logo != nullptr && m_LogoColor != Color::WHITE) {
        m_nLogoTime = m_nLogoTime + ticks;
        int alpha = m_nLogoTime < 1000 ? (int)(m_nLogoTime * 255 / 1000) : 255;
        m_LogoColor = Color((int)((unsigned int)alpha << 24 | 0xffffff));
        logo->SetColor(m_LogoColor);
    }
    CustomMenuButtonInterface *current = m_Buttons[m_nCurrentButton];
    if (current != nullptr && !IsKindOf(MenuHelpPage::CD) && !IsKindOf(MenuTutorialPage::CD) && current->IsKindOf(CustomMenuButton::CD) &&
        ((CustomMenuButton *)current)->GetMainButton()->m_uCurrentState == NamcoWorks::Grin::Standard::Button::STATE_IDLE) {
        current->SetButtonFocused(true);
        window->SetWasTouchLastInput(false);
    }
    return 0;
}

// 0x38d238: a page on screen is made again for the new size
void CustomMenuPage::OnParentResized()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    if (window == nullptr)
        return;
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    Page::OnParentResized();
    SetPosition(0, 0);
    if (!IsVisible() || (!IsModal() && window->GetGameInstance()->IsLoadingPageVisible()))
        return;
    bool resized = width != m_Layout.right - m_Layout.left || height != m_Layout.bottom - m_Layout.top;
    if (width != 0 && height != 0 && resized) {
        DeleteAllChildren();
        m_bResizing = true;
        OnPageLoaded();
        m_bResizing = false;
    }
}

// 0x2b4500
void CustomMenuPage::RefreshPageDisabledButtons()
{
}

// 0x2b4504
void CustomMenuPage::DoAction(unsigned int)
{
}

// 0x2b44b0
void CustomMenuPage::RefreshPage()
{
}

// 0x2b45ac
void CustomMenuPage::ScrollUsingInput(int)
{
}

// 0x2b45b0
void CustomMenuPage::Resume()
{
}

// 0x2b45b4
void CustomMenuPage::UpdateHiddenButtonPosition()
{
}

// ---------------------------------------------------------------- input

// 0x2ebd40
bool CustomMenuPage::OnTouch(TouchOutputEvent *event)
{
    PacManTEWindow::m_bHideGraphicsForTouchControllers = PacManTEWindow::m_bIsInputControllerConnected;
    if (!PacManTEWindow::m_bIsInputControllerConnected && !PacManTEWindow::IsDuringGameplay())
        SetSleepMode(true);
    if (event->m_eType == 0)
        PacManTEWindow::GetInstance()->SetWasTouchLastInput(true);
    return false;
}

// 0x2ebf10: acts when a key is let go. The keys are 0x400 and a Windows virtual key.
bool CustomMenuPage::OnKeyInput(int key, int, bool pressed)
{
    if (PacManTEWindow::m_bIsInputControllerConnected) {
        PacManTEWindow::m_bHideGraphicsForTouchControllers = true;
        SetSleepMode(false);
        if (!PacManTEWindow::IsDuringGameplay())
            SetSleepMode(true);
    }
    if (pressed)
        return true;
    int input = INPUT_NONE;
    switch (key) {
    case 0x426: input = INPUT_UP; break;
    case 0x428: input = INPUT_DOWN; break;
    case 0x425: input = INPUT_LEFT; break;
    case 0x427: input = INPUT_RIGHT; break;
    case 0x40d: input = INPUT_SELECT; break;
    case 0x408: input = PacManTEWindow::m_bIgnoreInputActionBack ? INPUT_NONE : INPUT_BACK; break;
    case 0x491: input = INPUT_7; break;
    }
    ProcessInputEvent(input);
    return true;
}

// 0x2bbc20: one step for a move, along the axis it went further on
bool CustomMenuPage::OnTrackballEvent(bool pressed, float x, float y)
{
    if (pressed) {
        ProcessInputEvent(INPUT_SELECT);
    } else if (m_bTrackballReady) {
        if (std::fabs(x) <= std::fabs(y))
            ProcessInputEvent(y < 0.0f ? INPUT_UP : INPUT_DOWN);
        else
            ProcessInputEvent(x < 0.0f ? INPUT_LEFT : INPUT_RIGHT);
        m_bTrackballReady = false;
    }
    return true;
}

// 0x2b459c
bool CustomMenuPage::OnAccelerometerEvent(float, float, float)
{
    return true;
}

// 0x3e0e10: back leaves the page, and select goes on from the title page or hurries the logo page along. With buttons,
// up and down (in a pop-up, left and right) move between them and select presses the current one, as left and right do
// for one with options. With a number, left makes it less, and right and select make it more. After a touch, select only
// shows the current button.
void CustomMenuPage::ProcessInputEvent(int input)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    Page *page = window->GetGameInstance()->m_pCurrentPage;
    if (page != nullptr && page->IsKindOf(TitlePage::CD)) {
        ((TitlePage *)page)->m_nTime = 0;
        if (input == INPUT_SELECT)
            DoAction(ACTION_CONTINUE);
    } else if (page != nullptr && page->IsKindOf(MenuMainPage::CD)) {
        ((MenuMainPage *)page)->m_nTime = 0;
    } else if (Desktop::m_pInstance->GetModalWidget() != nullptr && m_nButtons == 0) {
        DoAction(ACTION_BACK);
    } else if (page != nullptr && page->IsKindOf(LogoPage::CD) && input == INPUT_SELECT) {
        ((LogoPage *)page)->ResetCounter();
    }
    if (input == INPUT_BACK || input == INPUT_7) {
        if (!m_bBackPressed) {
            m_bBackPressed = true;
            DoAction(input == INPUT_BACK ? ACTION_BACK : ACTION_72);
        }
        return;
    }
    if (m_nButtons == 0)
        return;
    int next = m_eBackground == BACKGROUND_POPUP ? INPUT_RIGHT : INPUT_DOWN;
    int previous = m_eBackground == BACKGROUND_POPUP ? INPUT_LEFT : INPUT_UP;
    CustomMenuButtonInterface *current = m_Buttons[m_nCurrentButton];
    if (m_eBackground != BACKGROUND_POPUP && (input == INPUT_LEFT || input == INPUT_RIGHT || input == INPUT_SELECT) &&
        current != nullptr && current->IsKindOf(CustomMenuButton::CD)) {
        CustomMenuButton *button = (CustomMenuButton *)current;
        if (button->IsNumericButton())
            button->ChangeNumber(input == INPUT_LEFT ? -1 : 1);
        else if (button->IsOptionsButton())
            input = INPUT_SELECT;
    }
    if (input == next || input == previous) {
        PerformSelectAction(input == next ? INPUT_DOWN : INPUT_UP);
    } else if (input == INPUT_SELECT) {
        if (!window->WasTouchLastInput()) {
            m_Buttons[m_nCurrentButton]->SetButtonSelected();
        } else {
            window->SetWasTouchLastInput(false);
            m_Buttons[m_nCurrentButton]->SetButtonFocused(true);
            Desktop::m_pInstance->SetFocus(m_Buttons[m_nCurrentButton]);
        }
    }
}

// 0x38f900: the blue behind the text shows while the text is selected
void CustomMenuPage::HighlightFocusedArea()
{
    if (m_pTextGradient == nullptr || m_pZoneText == nullptr)
        return;
    const nwRectT<int> &zone = m_pZoneText->m_Layout;
    if (m_bTextSelected || m_bTextHeld)
        m_pTextGradient->SetSize(zone.right - zone.left, zone.bottom - zone.top);
    else
        m_pTextGradient->SetSize(1, 1);
}

// 0x3e1868, with ApplyScrollAreaSelection (0x3e1434): for a page with a text above its button. Up and down go from one
// to the other. Select presses the button, or takes hold of the text; then up and down scroll it, until select lets go.
// (The game's also has the text beside the buttons, for other pages.)
void CustomMenuPage::ProcessInputEventInScrollingPage(int input, int amount)
{
    CustomMenuButton *button = (CustomMenuButton *)m_Buttons[m_nCurrentButton];
    if (input == INPUT_BACK) {
        DoAction(ACTION_BACK);
    } else if (m_bTextHeld) {
        if (input == INPUT_UP)
            ScrollUsingInput(amount);
        else if (input == INPUT_DOWN)
            ScrollUsingInput(-amount);
        else if (input == INPUT_SELECT)
            m_bTextHeld = false;
    } else if (m_bTextSelected) {
        if (input == INPUT_UP || input == INPUT_DOWN) {
            m_bTextSelected = false;
            PacManTEWindow::GetInstance()->SetWasTouchLastInput(false);
            SetCurrentButtonFocused(true);
        } else if (input == INPUT_SELECT) {
            m_bTextHeld = true;
        }
    } else if (input == INPUT_UP) {
        m_bTextSelected = true;
        button->SetButtonFocused(false);
    } else if (input == INPUT_SELECT) {
        DoAction(button->m_uAction);
    }
}

// 0x35ba94: to the button before or after, and round from an end to the other
void CustomMenuPage::PerformSelectAction(int input)
{
    if (m_Buttons[m_nCurrentButton] == nullptr)
        return;
    m_Buttons[m_nCurrentButton]->SetButtonFocused(false);
    PacManTEWindow::GetInstance()->SetWasTouchLastInput(false);
    do {
        m_nCurrentButton = m_nCurrentButton + (input == INPUT_DOWN ? 1 : -1);
        if (m_nButtons <= m_nCurrentButton)
            m_nCurrentButton = 0;
        else if (m_nCurrentButton < 0)
            m_nCurrentButton = m_nButtons - 1;
    } while (m_Buttons[m_nCurrentButton] == nullptr);
    m_Buttons[m_nCurrentButton]->SetButtonFocused(true);
    ChangeCurrentMenuOptionId();
    Desktop::m_pInstance->SetFocus(m_Buttons[m_nCurrentButton]);
    TryVerticalScrollIfNotVisible();
}

// 0x31a23c: a button outside the list's part that shows is scrolled to the nearest edge of it
void CustomMenuPage::TryVerticalScrollIfNotVisible()
{
    CustomMenuButtonInterface *button = m_Buttons[m_nCurrentButton];
    if (IsButtonVisibleOnScreen(button))
        return;
    int height = m_pButtonsArea->m_Layout.bottom - m_pButtonsArea->m_Layout.top;
    int scrolled = m_pButtonsList->m_Layout.top;
    int target = height < scrolled + button->m_Layout.bottom ? height - button->m_Layout.bottom : -button->m_Layout.top;
    m_pButtonsList->ScrollManual(0.0f, (float)(target - scrolled), false);
    m_pButtonsList->RefreshScrollArea();
}

// 0x319920: one that is not in the list always is
bool CustomMenuPage::IsButtonVisibleOnScreen(CustomMenuButtonInterface *button)
{
    if (button->GetParent() != m_pButtonsList)
        return true;
    int x = 0, y = 0, areaX = 0, areaY = 0;
    button->GetAbsolutePosition(x, y);
    m_pButtonsArea->GetAbsolutePosition(areaX, areaY);
    return areaY <= y && y + (button->m_Layout.bottom - button->m_Layout.top) <=
                             areaY + (m_pButtonsArea->m_Layout.bottom - m_pButtonsArea->m_Layout.top);
}

// ---------------------------------------------------------------- background

// 0x3f39bc: the kinds rewritten so far. The title is a text's key; a pop-up has it as its text, and its buttons in
// columns.
void CustomMenuPage::SetBackgroundType(int type, const char *title, int columns)
{
    m_eBackground = type;
    m_nColumns = columns;
    if (type == BACKGROUND_POPUP) {
        MakePopupBackground(String(title));
        return;
    }
    if (type != BACKGROUND_TITLE && type != BACKGROUND_MENU && type != BACKGROUND_TABLE && type != BACKGROUND_TEXT &&
        type != BACKGROUND_GAMEPLAY && type != BACKGROUND_PLAIN && type != BACKGROUND_RESULTS)
        return;
    MakeBackgroundPicture();
    if (type == BACKGROUND_TITLE)
        MakeTitleBackground();
    else if (type == BACKGROUND_PLAIN)
        MakePlainBackground();
    else if (type != BACKGROUND_GAMEPLAY)
        MakeMenuBackground(String(title));
}

// part of SetBackgroundType in the game: a square from the page's bottom left corner, behind the page's own layers
void CustomMenuPage::MakeBackgroundPicture()
{
    if (m_pBackground != nullptr)
        return;
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    LayeredWidget *back = new LayeredWidget("LayeredWidget");
    back->SetParent(this);
    DynamicLayout *layout = back->CreateDynamicLayout();
    layout->SetDockFill();
    layout->UpdateLayout();
    layout->SetBorderAllSides(0);
    m_pBackground = new LayeredWidget("LayeredWidget");
    m_pBackground->SetParent(back);
    m_pBackground->SetPosition(0, 0);
    m_pBackground->SetSize(width, height);
    ImageLayer *picture = back->AddImageLayer("BKG", 0);
    int side = width < height ? height : width;
    picture->SetSize(side, side);
    picture->SetPos(0, height - picture->GetHeight());
    picture->SetImageName(PacManTEWindow::GetInstance()->GetPooledResourceName(ResourcesPool::IMAGE_BACKGROUND).c_str());
    picture->SetPaintMode(0);
}

// part of SetBackgroundType in the game: the corners, the top and the sides of a border, and its bottom from corner to
// corner
void CustomMenuPage::MakeBorder(MomongaSprite *grid, int marginX, int marginTop, int marginBottom)
{
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    ImageLayer *topLeft = AddImageLayerToBackground(grid, "BORDER_TOP_LEFT");
    topLeft->SetPos(marginX, marginTop);
    ImageLayer *topRight = AddImageLayerToBackground(grid, "BORDER_TOP_RIGHT");
    topRight->SetPos(width - topRight->GetWidth() - marginX, marginTop);
    ImageLayer *top = AddImageLayerToBackground(grid, "BORDER_TOP_CENTER_LEFT");
    top->SetPos(topLeft->GetPosX() + topLeft->GetWidth(), topLeft->GetPosY());
    top->SetSize(topRight->GetPosX() - top->GetPosX(), top->GetHeight());
    ImageLayer *bottomLeft = AddImageLayerToBackground(grid, "BORDER_BOTTOM_LEFT");
    bottomLeft->SetPos(marginX, height - bottomLeft->GetHeight() - marginBottom);
    ImageLayer *bottomRight = AddImageLayerToBackground(grid, "BORDER_BOTTOM_RIGHT");
    bottomRight->SetPos(width - bottomRight->GetWidth() - marginX, height - bottomRight->GetHeight() - marginBottom);
    ImageLayer *left = AddImageLayerToBackground(grid, "BORDER_CENTER_LEFT");
    left->SetPos(topLeft->GetPosX(), topLeft->GetPosY() + topLeft->GetHeight());
    left->SetSize(left->GetWidth(), bottomLeft->GetPosY() - left->GetPosY());
    ImageLayer *right = AddImageLayerToBackground(grid, "BORDER_CENTER_RIGHT");
    right->SetPos(topRight->GetPosX(), left->GetPosY());
    right->SetSize(right->GetWidth(), left->GetHeight());
    ImageLayer *bottom = AddImageLayerToBackground(grid, "BORDER_BOTTOM_CENTER_LEFT");
    bottom->SetPos(bottomLeft->GetPosX() + bottomLeft->GetWidth(), bottomLeft->GetPosY() + bottomLeft->GetHeight() - bottom->GetHeight());
    bottom->SetSize(bottomRight->GetPosX() - bottom->GetPosX(), bottom->GetHeight());
}

// no function of its own in the game: a rectangle filled with a module of one pixel
void CustomMenuPage::FillInside(MomongaSprite *grid, const char *module, const char *name, int left, int top, int right, int bottom)
{
    ImageLayer *layer = AddImageLayerToBackground(grid, module, name);
    layer->SetPos(left, top);
    layer->SetSize(right - left, bottom - top);
}

// no function of its own in the game
RichTextWidget *CustomMenuPage::MakeTitleWidget()
{
    RichTextWidget *title = new RichTextWidget("RichTextWidget");
    title->SetHAllign(TextRenderer::TRHALLIGN_CENTER);
    title->SetVAllign(TextRenderer::TRVALLIGN_CENTER);
    title->SetBkgColor(Color::TRANSPARENCY);
    title->SetReceiveInput(false);
    return title;
}

// what this part of SetBackgroundType makes: a neon border a fiftieth of the page's shorter side from its edges,
// everything outside the border covered, and an empty title at the bottom
void CustomMenuPage::MakeTitleBackground()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    MomongaSprite *title = window->GetPooledSprite(ResourcesPool::SPRITE_NAMCO_TITLE);
    int titleModule = title->GetModuleByName("namco_title");
    int titleWidth = title->m_pModuleWidth[titleModule];
    int titleHeight = title->m_pModuleHeight[titleModule];

    // the border goes nearer the page's top and bottom when 6 buttons would not fit in it
    MomongaSprite *grid = window->GetPooledSprite(ResourcesPool::SPRITE_BORDERS_INVERTED);
    int edges = grid->m_pModuleHeight[grid->GetModuleByName("BORDER_TOP_CENTER_LEFT")] +
                grid->m_pModuleHeight[grid->GetModuleByName("BORDER_BOTTOM_CENTER_LEFT")];
    int marginX = (width < height ? width : height) / 50;
    int marginY = marginX;
    nwRectT<int> button = GetButtonSize();
    int buttons = (button.bottom - button.top + GetButtonDistance()) * 6 - GetButtonDistance();
    if (height - marginX * 2 - edges < buttons) {
        marginY = marginX - (buttons + edges + marginX * 2 - height) / 2;
        if (marginY < 0)
            marginY = 0;
    }

    MakeBorder(grid, marginX, marginY, marginY);
    Layer *left = m_pBackground->GetLayer("BORDER_CENTER_LEFT", 0);
    Layer *right = m_pBackground->GetLayer("BORDER_CENTER_RIGHT", 0);
    Layer *top = m_pBackground->GetLayer("BORDER_TOP_CENTER_LEFT", 0);
    Layer *bottom = m_pBackground->GetLayer("BORDER_BOTTOM_CENTER_LEFT", 0);
    int outerBottom = bottom->GetPosY() + bottom->GetHeight();
    static const char INSIDE[] = "BORDER_INSIDE_CENTER_CENTER_LAYER";
    FillInside(grid, "INSIDE_ONLY", INSIDE, 0, 0, width, top->GetPosY());
    FillInside(grid, "INSIDE_ONLY", INSIDE, 0, outerBottom, width, height);
    FillInside(grid, "INSIDE_ONLY", INSIDE, 0, top->GetPosY(), left->GetPosX(), outerBottom);
    FillInside(grid, "INSIDE_ONLY", INSIDE, right->GetPosX() + right->GetWidth(), top->GetPosY(), width, outerBottom);

    // in a wide page the title is in what a square on the left leaves
    int titleLeft = left->GetPosX() + left->GetWidth();
    if (height < width)
        titleLeft = titleLeft + bottom->GetPosY() - (top->GetPosY() + top->GetHeight());
    m_pTitle = MakeTitleWidget();
    m_pTitle->SetPosition(titleLeft + ((right->GetPosX() - titleLeft) - titleWidth) / 2, bottom->GetPosY() - titleHeight);
    m_pTitle->SetSize(titleWidth, titleHeight);
    m_pTitle->SetParent(m_pBackground);
    SetAllZones(0, 0, width, height, width, height, 0);
}

// what this part of SetBackgroundType makes: a neon border, filled
void CustomMenuPage::MakePlainBackground()
{
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    int margin = (width < height ? width : height) / 50;
    MomongaSprite *grid = PacManTEWindow::GetInstance()->GetPooledSprite(ResourcesPool::SPRITE_BORDERS);
    MakeBorder(grid, margin, margin, margin);
    Layer *left = GetBackgroundLayer("BORDER_CENTER_LEFT");
    Layer *top = GetBackgroundLayer("BORDER_TOP_CENTER_LEFT");
    FillInside(grid, "INSIDE_ONLY", "BORDER_INSIDE_CENTER_CENTER_LAYER", left->GetPosX() + left->GetWidth(), top->GetPosY() + top->GetHeight(),
               GetBackgroundLayer("BORDER_CENTER_RIGHT")->GetPosX(), GetBackgroundLayer("BORDER_BOTTOM_CENTER_LEFT")->GetPosY());
    SetAllZones(0, 0, width, height, width, height, 0);
}

// part of SetBackgroundType in the game: in a wide page the results' box takes three quarters of a button, less when the
// buttons need the room, but not less than a third of the page or than its title
int CustomMenuPage::GetResultsBoxWidth(MomongaSprite *grid, int margin)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    auto moduleWidth = [grid](const char *name) { return (int)grid->m_pModuleWidth[grid->GetModuleByName(name)]; };
    int pageWidth = m_Layout.right - m_Layout.left;
    nwRectT<int> button = GetButtonSize();
    int buttonWidth = button.right - button.left;
    int room = pageWidth - buttonWidth - margin * 2 - moduleWidth("BORDER_TOP_LEFT") * 2 - moduleWidth("BORDER_TITLE_TOP_LEFT") -
               moduleWidth("BORDER_TITLE_TOP_RIGHT");
    TextRenderer renderer(window->GetPooledResourceFont(ResourcesPool::FONT_TITLE), 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
    int titleWidth = renderer.GetTextLength(TextManager::m_pKernelModuleInst->GetString(String("RESULTS"))->c_str());
    return std::max(std::max(std::min(buttonWidth * 3 / 4, room), pageWidth / 3), titleWidth);
}

// what this part of SetBackgroundType makes: a neon border, filled, with the page's title in a box of its own on the
// bottom edge; the game's logo over the top edge or, in a wide page, over the box (a wide page of text has none); and
// the zones for the buttons and the text
void CustomMenuPage::MakeMenuBackground(const String &title)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    bool wide = height < width;
    MomongaSprite *grid = window->GetPooledSprite(ResourcesPool::SPRITE_BORDERS);
    auto module = [grid](const char *name) {
        int index = grid->GetModuleByName(name);
        return nwRectT<int>(grid->m_pModuleX[index], grid->m_pModuleY[index], grid->m_pModuleWidth[index],
                            grid->m_pModuleHeight[index]);
    };
    auto moduleWidth = [&module](const char *name) { return module(name).right - module(name).left; };
    auto moduleHeight = [&module](const char *name) { return module(name).bottom - module(name).top; };

    MomongaSprite *gameTitle = window->GetPooledSprite(ResourcesPool::SPRITE_GAME_TITLE);
    int logoModule = gameTitle->GetModuleByName("MENU_GAME_TITLE_LOGO");
    int logoWidth = gameTitle->m_pModuleWidth[logoModule];
    int logoHeight = gameTitle->m_pModuleHeight[logoModule];
    int margin = (wide ? height : width) / 50;
    bool results = m_eBackground == BACKGROUND_RESULTS;
    int marginTop = wide || results ? margin : logoHeight / 3 + logoHeight / 12;

    // The sprite has the parts put together as an example: MENU_TITLE is where a title goes in its box, and GAME_TITLE
    // where the logo goes in a box the menus do not draw. The box is as wide as that one would be around the logo.
    nwRectT<int> titlePlace = module("MENU_TITLE");
    int titleLeft = module("BORDER_TITLE_BOTTOM_LEFT").left - titlePlace.left;
    int titleRight = module("BORDER_TITLE_BOTTOM_RIGHT").left - titlePlace.right;
    int titleTop = module("BORDER_TITLE_TOP_CENTER").top - titlePlace.top;
    int titleBottom = module("BORDER_TITLE_BOTTOM_LEFT").top - titlePlace.bottom;
    int boxCenter = (wide && results ? GetResultsBoxWidth(grid, margin) : logoWidth) + (module("GAME_TITLE").left - module("BORDER_LOGO_BOTTOM_LEFT").right) * 2 +
                    moduleWidth("BORDER_LOGO_TOP_RIGHT") + moduleWidth("BORDER_LOGO_TOP_LEFT") -
                    moduleWidth("BORDER_TITLE_BOTTOM_LEFT") - moduleWidth("BORDER_TITLE_BOTTOM_RIGHT");

    // its sides are at least as high as a line of the title, and in a wide page as a button
    int above = titlePlace.top - module("BORDER_TITLE_TOP_LEFT").bottom;
    int sides = window->GetPooledResourceFont(ResourcesPool::FONT_TITLE)->GetFontHeight() + above + titleBottom;
    if (sides < 1)
        sides = 1;
    int wanted;
    if (wide) {
        MomongaSprite *social = window->GetPooledSprite(ResourcesPool::SPRITE_SOCIAL_ICONS);
        wanted = social->m_pModuleHeight[social->GetModuleByName("idle_facebook")];
        nwRectT<int> button = GetButtonSize();
        if (wanted < button.bottom - button.top)
            wanted = button.bottom - button.top;
        wanted = wanted + moduleHeight("BORDER_BOTTOM_CENTER_RIGHT") - moduleHeight("BORDER_TITLE_BOTTOM_RIGHT") -
                 moduleHeight("BORDER_TITLE_TOP_RIGHT");
    } else {
        MomongaSprite *namcoTitle = window->GetPooledSprite(ResourcesPool::SPRITE_NAMCO_TITLE);
        wanted = namcoTitle->m_pModuleHeight[namcoTitle->GetModuleByName("namco_title")] - margin -
                 moduleHeight("BORDER_TITLE_BOTTOM_LEFT") - above;
    }
    if (sides < wanted)
        sides = wanted;
    int boxX = wide ? margin + moduleWidth("BORDER_TOP_LEFT") + moduleWidth("BORDER_TOP_CENTER_LEFT")
                    : (width - logoWidth) / 2 + module("BORDER_LOGO_TOP_LEFT").left - module("GAME_TITLE").left;
    if (!title.IsEmpty()) {
        int titleHeight = sides + moduleHeight("BORDER_TITLE_TOP_LEFT") + titleTop - titleBottom;
        RichTextWidget *text = CreateStandardRichTextWidgetWithKey(title,
            nwRectT<int>(0, 0, moduleWidth("BORDER_TITLE_TOP_LEFT") + boxCenter - titleRight + titleLeft, titleHeight),
            String("MENU_TITLE_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
        sides = sides + (text->m_Layout.bottom - text->m_Layout.top) - titleHeight;
        delete text;
    }

    MakeBorder(grid, margin, marginTop, margin);
    Layer *left = m_pBackground->GetLayer("BORDER_CENTER_LEFT", 0);
    Layer *right = m_pBackground->GetLayer("BORDER_CENTER_RIGHT", 0);
    Layer *top = m_pBackground->GetLayer("BORDER_TOP_CENTER_LEFT", 0);
    Layer *bottom = m_pBackground->GetLayer("BORDER_BOTTOM_CENTER_LEFT", 0);
    int bottomRight = bottom->GetPosX() + bottom->GetWidth();

    // the title's box, which the bottom edge stops at on both sides
    ImageLayer *boxBottomLeft = AddImageLayerToBackground(grid, "BORDER_TITLE_BOTTOM_LEFT");
    boxBottomLeft->SetPos(boxX, height - boxBottomLeft->GetHeight() - margin);
    ImageLayer *boxLeft = AddImageLayerToBackground(grid, "BORDER_TITLE_CENTER_LEFT");
    boxLeft->SetPos(boxX, boxBottomLeft->GetPosY() - sides);
    boxLeft->SetSize(boxLeft->GetWidth(), sides);
    ImageLayer *boxTopLeft = AddImageLayerToBackground(grid, "BORDER_TITLE_TOP_LEFT");
    boxTopLeft->SetPos(boxX, boxLeft->GetPosY() - boxTopLeft->GetHeight());
    ImageLayer *boxTop = AddImageLayerToBackground(grid, "BORDER_TITLE_TOP_CENTER");
    boxTop->SetPos(boxX + boxTopLeft->GetWidth(), boxTopLeft->GetPosY());
    boxTop->SetSize(boxCenter, boxTop->GetHeight());
    ImageLayer *boxTopRight = AddImageLayerToBackground(grid, "BORDER_TITLE_TOP_RIGHT");
    boxTopRight->SetPos(boxTop->GetPosX() + boxCenter, boxTop->GetPosY());
    ImageLayer *boxRight = AddImageLayerToBackground(grid, "BORDER_TITLE_CENTER_RIGHT");
    boxRight->SetPos(boxTopRight->GetPosX(), boxTopRight->GetPosY() + boxTopRight->GetHeight());
    boxRight->SetSize(boxRight->GetWidth(), sides);
    ImageLayer *boxBottomRight = AddImageLayerToBackground(grid, "BORDER_TITLE_BOTTOM_RIGHT");
    boxBottomRight->SetPos(boxRight->GetPosX(), boxRight->GetPosY() + sides);
    bottom->SetSize(boxX - bottom->GetPosX(), bottom->GetHeight());
    ImageLayer *bottomAfter = AddImageLayerToBackground(grid, "BORDER_BOTTOM_CENTER_RIGHT");
    bottomAfter->SetPos(boxBottomRight->GetPosX() + boxBottomRight->GetWidth(), bottom->GetPosY());
    bottomAfter->SetSize(bottomRight - bottomAfter->GetPosX(), bottomAfter->GetHeight());
    ImageLayer *boxBottom = AddImageLayerToBackground(grid, "BORDER_TITLE_BOTTOM_CENTER");
    boxBottom->SetPos(boxBottomLeft->GetPosX() + boxBottomLeft->GetWidth(), boxBottomLeft->GetPosY());
    boxBottom->SetSize(boxCenter, boxBottom->GetHeight());
    FillInside(grid, "INSIDE_ONLY_PINK", "BORDER_INSIDE_CENTER_CENTER_LAYER", boxTop->GetPosX(),
               boxTopLeft->GetPosY() + boxTopLeft->GetHeight(), boxTopRight->GetPosX(), boxBottomLeft->GetPosY());

    // the title and, behind it, its shadow one pixel (at a width of 320) up and left
    int shorter = DeviceProfile::m_nScreenWidth < DeviceProfile::m_nScreenHeight ? DeviceProfile::m_nScreenWidth
                                                                                 : DeviceProfile::m_nScreenHeight;
    int offset = shorter < 320 ? 1 : shorter / 320;
    int titleX = boxX - titleLeft;
    int titleY = boxTop->GetPosY() - titleTop;
    int titleWidth = boxBottomRight->GetPosX() - titleRight - titleX;
    int titleHeight = boxBottomLeft->GetPosY() - titleBottom - titleY;
    m_pTitleShadow = MakeTitleWidget();
    m_pTitleShadow->SetParent(m_pBackground);
    m_pTitleShadow->SetPosition(titleX - offset, titleY - offset);
    m_pTitleShadow->SetSize(titleWidth, titleHeight);
    m_pTitle = MakeTitleWidget();
    m_pTitle->SetPosition(titleX, titleY);
    m_pTitle->SetSize(titleWidth, titleHeight);
    m_pTitle->SetParent(m_pBackground);
    if (!title.IsEmpty())
        SetMenuTitleByKey(title);

    // inside the border: left and right of the box, and above it
    int insideLeft = left->GetPosX() + left->GetWidth();
    int insideRight = right->GetPosX();
    int insideTop = top->GetPosY() + top->GetHeight();
    FillInside(grid, "INSIDE_ONLY", "BORDER_INSIDE_TOP_LEFT_LAYER", insideLeft, boxTop->GetPosY(), boxX, bottom->GetPosY());
    FillInside(grid, "INSIDE_ONLY", "BORDER_INSIDE_TOP_RIGHT_LAYER", boxRight->GetPosX() + boxRight->GetWidth(),
               boxTop->GetPosY(), insideRight, bottomAfter->GetPosY());
    FillInside(grid, "INSIDE_ONLY", "BORDER_INSIDE_CENTER_CENTER_LAYER", insideLeft, insideTop, insideRight, boxTop->GetPosY());

    // the logo above the middle of the box, and an unseen layer that keeps the buttons away from it
    if (!wide || m_eBackground != BACKGROUND_TEXT) {
        ImageLayer *logo = AddImageLayerToBackground(gameTitle, "MENU_GAME_TITLE_LOGO");
        logo->SetPos(boxTop->GetPosX() + boxTop->GetWidth() / 2 - logo->GetWidth() / 2, wide ? marginTop / 2 : logoHeight / 12);
        ImageLayer *space = m_pBackground->AddImageLayer("MENU_GAME_TITLE_YOFFSET_BETWEEN_LOGO_AND_BUTTONS", 0);
        space->SetPos(logo->GetPosX(), logo->GetPosY() + logo->GetHeight());
        space->SetSize(logo->GetWidth(), logo->GetHeight() / 2);
        space->SetVisible(false);
        ImageLayer *trademark = AddImageLayerToBackground(gameTitle, "MENU_GAME_TITLE_TRADEMARK");
        trademark->SetPos(logo->GetPosX() + logo->GetWidth(), logo->GetPosY());
    }

    SetAllZones(0, 0, width, height, width, height, 0);
    if (m_eBackground == BACKGROUND_TEXT)
        SetTextPageZones(wide);
    else if (m_eBackground == BACKGROUND_TABLE)
        SetTablePageZones(wide);
    else if (!results)
        SetMenuZones(wide);
}

// part of SetBackgroundType in the game: the main menu's buttons go below the logo or, in a wide page, right of the box
void CustomMenuPage::SetMenuZones(bool wide)
{
    Layer *left = m_pBackground->GetLayer("BORDER_CENTER_LEFT", 0);
    Layer *top = m_pBackground->GetLayer("BORDER_TOP_CENTER_LEFT", 0);
    Layer *boxRight = m_pBackground->GetLayer("BORDER_TITLE_CENTER_RIGHT", 0);
    int x = left->GetPosX() + left->GetWidth();
    int y = GetBottomLogoLayer()->GetPosY() + GetBottomLogoLayer()->GetHeight();
    int bottom = m_pBackground->GetLayer("BORDER_TITLE_TOP_CENTER", 0)->GetPosY();
    if (wide) {
        x = boxRight->GetPosX() + boxRight->GetWidth();
        y = top->GetPosY() + top->GetHeight();
        bottom = m_pBackground->GetLayer("BORDER_BOTTOM_CENTER_RIGHT", 0)->GetPosY();
    }
    y = y + GetMenuItemsDistance();
    bottom = bottom - GetMenuItemsDistance();
    SetButtonsZone(x, y, m_pBackground->GetLayer("BORDER_CENTER_RIGHT", 0)->GetPosX() - x, bottom - y + 2);
}

// part of SetBackgroundType in the game: the table is where a menu has its buttons, and the button in the text's zone, which
// is above the box or, in a wide page, at the bottom right. There the picture has its place above the box.
void CustomMenuPage::SetTablePageZones(bool wide)
{
    Layer *left = m_pBackground->GetLayer("BORDER_CENTER_LEFT", 0);
    Layer *top = m_pBackground->GetLayer("BORDER_TOP_CENTER_LEFT", 0);
    Layer *boxRight = m_pBackground->GetLayer("BORDER_TITLE_CENTER_RIGHT", 0);
    int insideLeft = left->GetPosX() + left->GetWidth();
    int insideRight = m_pBackground->GetLayer("BORDER_CENTER_RIGHT", 0)->GetPosX();
    int insideTop = top->GetPosY() + top->GetHeight();
    int logoBottom = GetBottomLogoLayer()->GetPosY() + GetBottomLogoLayer()->GetHeight();
    int boxTop = m_pBackground->GetLayer("BORDER_TITLE_TOP_CENTER", 0)->GetPosY();
    int line = PacManTEWindow::GetInstance()->GetPooledResourceFont(ResourcesPool::FONT_HELP)->GetFontHeight();
    int distance = GetMenuItemsDistance();
    nwRectT<int> button = GetButtonSize();
    int buttonHeight = button.bottom - button.top;
    int x = insideLeft + line / 2;
    int width = insideRight - insideLeft - line;
    int y = std::max(logoBottom + distance, insideTop);
    int buttonY = boxTop - buttonHeight - distance;
    if (wide) {
        x = boxRight->GetPosX() + boxRight->GetWidth();
        width = insideRight - x;
        y = insideTop + distance + line;
        buttonY = m_pBackground->GetLayer("BORDER_BOTTOM_CENTER_RIGHT", 0)->GetPosY() - buttonHeight - distance / 2;
        SetMenuLogoZone(insideLeft, logoBottom, x - insideLeft, boxTop - logoBottom);
    }
    int height = buttonY - y - distance - line;
    m_pTextGradient = new GradientLayer(Color(0x00052082), Color(0x00052082), Color((int)0xff052082), Color((int)0xff052082));
    m_pTextGradient->SetPos(x, y - line / 4);
    m_pTextGradient->SetSize(width, height + line / 4 * 2);
    m_pBackground->AddLayer(m_pTextGradient, 0);
    SetTextZone(x, buttonY, width, buttonHeight);
    SetButtonsZone(x, y, width, height + 2);
}

// part of SetBackgroundType in the game: one button above the box or, in a wide page, right of it, and the text in the
// rest of the border, half a line of it from the edges
void CustomMenuPage::SetTextPageZones(bool wide)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    Layer *left = m_pBackground->GetLayer("BORDER_CENTER_LEFT", 0);
    Layer *top = m_pBackground->GetLayer("BORDER_TOP_CENTER_LEFT", 0);
    Layer *boxRight = m_pBackground->GetLayer("BORDER_TITLE_CENTER_RIGHT", 0);
    int right = m_pBackground->GetLayer("BORDER_CENTER_RIGHT", 0)->GetPosX();
    int line = window->GetPooledResourceFont(ResourcesPool::FONT_HELP)->GetFontHeight();
    int half = GetMenuItemsDistance() / 2;
    nwRectT<int> button = GetButtonSize();
    int buttonHeight = button.bottom - button.top;

    int x = left->GetPosX() + left->GetWidth();
    int bottom = m_pBackground->GetLayer("BORDER_TITLE_TOP_CENTER", 0)->GetPosY();
    int textTop, textBottom;
    if (wide) {
        x = boxRight->GetPosX() + boxRight->GetWidth();
        bottom = boxRight->GetPosY() + boxRight->GetHeight();
        textTop = top->GetPosY() + top->GetHeight() + line / 2;
        textBottom = bottom - buttonHeight - half - GetMenuItemsDistance() - line;
    } else {
        // less the shadow under the frame of a button
        MomongaSprite *frame = window->GetPooledSprite(ResourcesPool::SPRITE_MENU_BUTTON);
        int first = frame->GetModuleByName("idle_upleft");
        int last = frame->GetModuleByName("idle_downright");
        int shadow = frame->m_pModuleY[last] + frame->m_pModuleHeight[last] - frame->m_pModuleY[first] -
                     frame->m_pModuleHeight[frame->GetModuleByName("real_button_height")];
        textTop = GetBottomLogoLayer()->GetPosY() + GetBottomLogoLayer()->GetHeight() + line / 2;
        textBottom = bottom - buttonHeight - half * 2 - shadow;
    }
    int textX = top->GetPosX() + line / 2;
    int textWidth = top->GetWidth() - line;
    m_pTextGradient = new GradientLayer(Color(0x00052082), Color(0x00052082), Color((int)0xff052082), Color((int)0xff052082));
    m_pTextGradient->SetPos(textX, textTop);
    m_pTextGradient->SetSize(textWidth, textBottom - textTop);
    m_pBackground->AddLayer(m_pTextGradient, 0);
    SetTextZone(textX, textTop, textWidth, textBottom - textTop);
    SetButtonsZone(x, bottom - buttonHeight - half, right - x, buttonHeight + half + 2);
    if (m_pZoneText == nullptr)
        return;
    m_pScrollableText = new CustomScrollableText(line / 2, line / 2, textWidth - line, textBottom - textTop - line);
    m_pScrollableText->SetParent(m_pZoneText);
}

// what this part of SetBackgroundType makes: the page under it darkened, and in the middle a neon border as high as the
// text and a row of buttons need, filled with black. (Only with buttons so far; the game has pop-ups without, too.)
void CustomMenuPage::MakePopupBackground(const String &text)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    m_pBackground = new LayeredWidget("LayeredWidget");
    m_pBackground->SetParent(this);
    m_pBackground->SetPosition(0, 0);
    m_pBackground->SetSize(width, height);
    ColorLayer *outer = new ColorLayer(Color((int)0x90101010));
    outer->SetPos(0, 0);
    outer->SetSize(width, height);
    outer->SetName("POPUP_OUTER_BKG_LAYER_NAME");
    m_pBackground->AddLayer(outer, 0);
    ColorLayer *inner = new ColorLayer(Color((int)0xff000000));
    inner->SetName("POPUP_INNER_BKG_LAYER_NAME");
    m_pBackground->AddLayer(inner, 0);

    // how far the black goes under each side of the border
    MomongaSprite *grid = window->GetPooledSprite(ResourcesPool::SPRITE_BORDERS);
    int topLeft = grid->GetModuleByName("BORDER_TOP_LEFT");
    int topRight = grid->GetModuleByName("BORDER_TOP_RIGHT");
    int bottomLeft = grid->GetModuleByName("BORDER_BOTTOM_LEFT");
    int fillTopLeft = grid->GetModuleByName("INSIDE_FILL_TOP_LEFT");
    int fillTopRight = grid->GetModuleByName("INSIDE_FILL_TOP_RIGHT");
    int fillBottomLeft = grid->GetModuleByName("INSIDE_FILL_BOTTOM_LEFT");
    int fillLeft = grid->m_pModuleX[fillTopLeft] - grid->m_pModuleX[topLeft];
    int fillTop = grid->m_pModuleY[fillTopLeft] - grid->m_pModuleY[topLeft];
    int fillRight = grid->m_pModuleX[fillTopRight] + grid->m_pModuleWidth[fillTopRight] - grid->m_pModuleX[topRight];
    int fillBottom = grid->m_pModuleY[fillBottomLeft] + grid->m_pModuleHeight[fillBottomLeft] - grid->m_pModuleY[bottomLeft];

    int marginX = height < width ? width / 6 : width / 50;
    int line = window->GetPooledResourceFont(ResourcesPool::FONT_HELP)->GetFontHeight();
    int distance = GetMenuItemsDistance();
    nwRectT<int> button = GetPopupButtonSize();
    int buttonHeight = button.bottom - button.top;
    int innerX = marginX + fillLeft;
    int innerWidth = width - grid->m_pModuleWidth[topRight] - marginX + fillRight - innerX;
    int textWidth = innerWidth - distance;

    // the text's height: a line, or more when it does not fit in one
    CustomScrollableText *measured = new CustomScrollableText(0, 0, textWidth, line);
    measured->SetCustomText(*TextManager::m_pKernelModuleInst->GetString(text), String("HELP_TEXT_SETTINGS"));
    int textHeight = line < measured->GetTextHeight() ? measured->GetTextHeight() : line;
    delete measured;
    int around = fillTop - fillBottom + grid->m_pModuleHeight[bottomLeft] + line * 2 + distance + buttonHeight;
    textHeight = std::min(textHeight, height - around);     // it scrolls when the page is too low for it
    int innerHeight = line + textHeight + line + distance + buttonHeight;
    int marginY = (height - (fillTop + innerHeight - fillBottom + grid->m_pModuleHeight[bottomLeft])) / 2;
    MakeBorder(grid, marginX, marginY, marginY);
    int innerY = marginY + fillTop;
    inner->SetPos(innerX, innerY);
    inner->SetSize(innerWidth, m_pBackground->GetLayer("BORDER_BOTTOM_LEFT", 0)->GetPosY() + fillBottom - innerY);

    SetAllZones(0, 0, width, height, width, height, 0);
    int x = innerX + distance / 2;
    int y = innerY + line;
    textHeight = inner->GetHeight() - line * 2 - buttonHeight - distance;
    SetTextZone(x, y, textWidth, textHeight);
    SetButtonsZone(x, y + textHeight + line, textWidth, buttonHeight);
    if (m_pZoneText == nullptr)
        return;
    m_pScrollableText = new CustomScrollableText(0, 0, textWidth, textHeight);
    m_pScrollableText->SetTextHAllign(TextRenderer::TRHALLIGN_CENTER);
    m_pScrollableText->SetTextVAllign(TextRenderer::TRVALLIGN_CENTER);
    m_pScrollableText->SetParent(m_pZoneText);
    SetCustomMenuText(text);
}

// 0x38f46c: makes a pop-up higher in the middle of the page, for buttons that need it
void CustomMenuPage::GrowPopup(int height)
{
    static const struct { const char *name; int up; int grows; } parts[] = {
        { "BORDER_TOP_LEFT", 1, 0 }, { "BORDER_TOP_RIGHT", 1, 0 }, { "BORDER_TOP_CENTER_LEFT", 1, 0 },
        { "BORDER_BOTTOM_LEFT", -1, 0 }, { "BORDER_BOTTOM_RIGHT", -1, 0 }, { "BORDER_BOTTOM_CENTER_LEFT", -1, 0 },
        { "BORDER_CENTER_LEFT", 1, 1 }, { "BORDER_CENTER_RIGHT", 1, 1 }, { "POPUP_INNER_BKG_LAYER_NAME", 1, 1 },
    };
    for (const auto &part : parts) {
        Layer *layer = m_pBackground->GetLayer(part.name, 0);
        layer->SetPos(layer->GetPosX(), layer->GetPosY() - height / 2 * part.up);
        layer->SetSize(layer->GetWidth(), layer->GetHeight() + height * part.grows);
    }
    if (m_pZoneText != nullptr)
        m_pZoneText->SetPosition(m_pZoneText->m_Layout.left, m_pZoneText->m_Layout.top - height / 2);
    int width = m_pZoneButtons->m_Layout.right - m_pZoneButtons->m_Layout.left;
    int zoneHeight = m_pZoneButtons->m_Layout.bottom - m_pZoneButtons->m_Layout.top + height;
    m_pZoneButtons->SetPosition(m_pZoneButtons->m_Layout.left, m_pZoneButtons->m_Layout.top - height / 2);
    m_pZoneButtons->SetSize(width, zoneHeight);
    m_pButtonsArea->SetSize(width, zoneHeight);
}

// 0x3ecbbc: a text by its key, in the text's zone
void CustomMenuPage::SetCustomMenuText(const String &key)
{
    if (m_pScrollableText != nullptr && TextManager::m_pKernelModuleInst != nullptr)
        m_pScrollableText->SetCustomText(*TextManager::m_pKernelModuleInst->GetString(key), String("HELP_TEXT_SETTINGS"));
}

// 0x3eb558, with SetMenuTitleByValue (0x3eb36c)
void CustomMenuPage::SetMenuTitleByKey(const String &key)
{
    TextManager *texts = TextManager::m_pKernelModuleInst;
    if (texts == nullptr)
        return;
    StringUTF8 text = *texts->GetString(key);
    m_pTitle->BuildRTObject((*texts->GetString(String("MENU_TITLE_SETTINGS")) + text).c_str());
    if (m_pTitleShadow != nullptr)
        m_pTitleShadow->BuildRTObject((*texts->GetString(String("MENU_TITLE_AUX_BLUE_SETTINGS")) + text).c_str());
}

// 0x397b2c: a module of a sprite as a layer of its own size
ImageLayer *CustomMenuPage::AddImageLayerToWidget(LayeredWidget *widget, MomongaSprite *sprite, const char *module, const char *name)
{
    int index = sprite->GetModuleByName(module);
    ImageLayer *layer = widget->AddImageLayer(name, 0);
    layer->SetImageName(sprite->m_pImage->m_sSource.c_str());
    layer->SetPos(0, 0);
    layer->SetTextureCoordinates(sprite->m_pModuleX[index], sprite->m_pModuleY[index], sprite->m_pModuleWidth[index],
                                 sprite->m_pModuleHeight[index]);
    layer->SetSize(sprite->m_pModuleWidth[index], sprite->m_pModuleHeight[index]);
    return layer;
}

// 0x397c04
ImageLayer *CustomMenuPage::AddImageLayerToWidget(LayeredWidget *widget, MomongaSprite *sprite, const char *module)
{
    return AddImageLayerToWidget(widget, sprite, module, module);
}

// 0x39807c
ImageLayer *CustomMenuPage::AddImageLayerToBackground(MomongaSprite *sprite, const char *module, const char *name)
{
    return AddImageLayerToWidget(m_pBackground, sprite, module, name);
}

// 0x398084
ImageLayer *CustomMenuPage::AddImageLayerToBackground(MomongaSprite *sprite, const char *module)
{
    return AddImageLayerToBackground(sprite, module, module);
}

// 0x397c0c: a border from the sprite's parts, along the widget's edges, and filled
void CustomMenuPage::AddNineGridImageLayer(MomongaSprite *sprite, LayeredWidget *widget, int width, int height)
{
    ImageLayer *topLeft = AddImageLayerToWidget(widget, sprite, "BORDER_TOP_LEFT");
    ImageLayer *topRight = AddImageLayerToWidget(widget, sprite, "BORDER_TOP_RIGHT");
    ImageLayer *bottomLeft = AddImageLayerToWidget(widget, sprite, "BORDER_BOTTOM_LEFT");
    ImageLayer *bottomRight = AddImageLayerToWidget(widget, sprite, "BORDER_BOTTOM_RIGHT");
    ImageLayer *left = AddImageLayerToWidget(widget, sprite, "BORDER_CENTER_LEFT");
    ImageLayer *right = AddImageLayerToWidget(widget, sprite, "BORDER_CENTER_RIGHT");
    ImageLayer *bottom = AddImageLayerToWidget(widget, sprite, "BORDER_BOTTOM_CENTER_LEFT");
    ImageLayer *top = AddImageLayerToWidget(widget, sprite, "BORDER_TOP_CENTER_LEFT");
    int sidesHeight = height - topLeft->GetHeight() - bottomLeft->GetHeight();
    int middleWidth = width - topLeft->GetWidth() - topRight->GetWidth();
    topLeft->SetPos(0, 0);
    topRight->SetPos(width - topRight->GetWidth(), 0);
    bottomLeft->SetPos(0, height - bottomLeft->GetHeight());
    bottomRight->SetPos(width - bottomRight->GetWidth(), height - bottomRight->GetHeight());
    left->SetPos(0, topLeft->GetHeight());
    left->SetSize(left->GetWidth(), sidesHeight);
    right->SetPos(width - topRight->GetWidth(), topLeft->GetHeight());
    right->SetSize(right->GetWidth(), sidesHeight);
    bottom->SetPos(bottomLeft->GetWidth(), height - bottom->GetHeight());
    bottom->SetSize(middleWidth, bottom->GetHeight());
    top->SetPos(topLeft->GetWidth(), 0);
    top->SetSize(middleWidth, top->GetHeight());
    ImageLayer *inside = AddImageLayerToWidget(widget, sprite, "INSIDE_ONLY");
    inside->SetPos(left->GetWidth(), top->GetHeight());
    inside->SetSize(right->GetPosX() - left->GetWidth(), bottom->GetPosY() - top->GetHeight());
}

// ---------------------------------------------------------------- zones

// 0x2ca4c8: the page itself for one that is not made
Widget *CustomMenuPage::GetFirstLayeredWidgetNonNULL(LayeredWidget *widget)
{
    if (widget != nullptr)
        return widget;
    return this;
}

// 0x2ca4d4
Widget *CustomMenuPage::GetBackGround()
{
    return GetFirstLayeredWidgetNonNULL(m_pBackground);
}

// no function of its own in the game
Layer *CustomMenuPage::GetBackgroundLayer(const char *name)
{
    return m_pBackground->GetLayer(name, 0);
}

// 0x2ca4fc
Widget *CustomMenuPage::GetZoneVHCenter()
{
    return GetFirstLayeredWidgetNonNULL(m_pZoneVHCenter);
}

// 0x2ca524
Widget *CustomMenuPage::GetZoneButtons()
{
    if (m_pZoneButtons != nullptr)
        return m_pZoneButtons;
    return GetZoneVHCenter();
}

// 0x2ca554
Widget *CustomMenuPage::GetZoneMenuLogo()
{
    if (m_pZoneMenuLogo != nullptr)
        return m_pZoneMenuLogo;
    return GetZoneVHCenter();
}

// 0x32eb60: the lowest of the background's logo, or the space kept below it
Layer *CustomMenuPage::GetBottomLogoLayer()
{
    static const char *const names[] = {"MENU_GAME_TITLE_TOURNAMENT", "MENU_GAME_TITLE_YOFFSET_BETWEEN_LOGO_AND_BUTTONS",
                                        "MENU_GAME_TITLE_LITE"};
    for (const char *name : names) {
        Layer *layer = m_pBackground->GetLayer(name, 0);
        if (layer != nullptr)
            return layer;
    }
    return m_pBackground->GetLayer("MENU_GAME_TITLE_LOGO", 0);
}

// 0x2ca538
RichTextWidget *CustomMenuPage::GetTitleWidget()
{
    return m_pTitle;
}

// 0x3b7ba0: made on the background when it is not yet and would not be empty. (The game also passes a colour for
// each zone, and does not use it.)
LayeredWidget *CustomMenuPage::SetZone(LayeredWidget *zone, int x, int y, int width, int height)
{
    if (zone == nullptr && 0 < width && 0 < height) {
        zone = new LayeredWidget("LayeredWidget");
        zone->SetParent(GetBackGround());
        zone->SetPosition(x, y);
        zone->SetSize(width, height);
    }
    return zone;
}

// 0x3b7c68: three rows of three zones inside the border, from where the middle one is
void CustomMenuPage::SetAllZones(int x, int y, int width, int height, int pageWidth, int pageHeight, int border)
{
    int insideWidth = pageWidth - border * 2;
    int insideHeight = pageHeight - border * 2;
    int sideWidth = x - border;
    int centerWidth = insideWidth - sideWidth * 2;
    int rightX = border + insideWidth - sideWidth;
    int topHeight = y - border;
    int bottomY = y + height;
    int bottomHeight = insideHeight + border - bottomY;
    int centerHeight = insideHeight - topHeight - bottomHeight;
    m_pZoneTopLeft = SetZone(m_pZoneTopLeft, border, border, sideWidth, topHeight);
    m_pZoneTopCenter = SetZone(m_pZoneTopCenter, x, border, centerWidth, topHeight);
    m_pZoneTopRight = SetZone(m_pZoneTopRight, rightX, border, sideWidth, topHeight);
    m_pZoneVCenterLeft = SetZone(m_pZoneVCenterLeft, border, y, sideWidth, centerHeight);
    m_pZoneVHCenter = SetZone(m_pZoneVHCenter, x, y, centerWidth, centerHeight);
    m_pZoneVCenterRight = SetZone(m_pZoneVCenterRight, rightX, y, sideWidth, centerHeight);
    m_pZoneBottomLeft = SetZone(m_pZoneBottomLeft, border, bottomY, sideWidth, bottomHeight);
    m_pZoneBottomCenter = SetZone(m_pZoneBottomCenter, x, bottomY, centerWidth, bottomHeight);
    m_pZoneBottomRight = SetZone(m_pZoneBottomRight, rightX, bottomY, sideWidth, bottomHeight);
}

// 0x3b8080, and the end of SetBackgroundType: with the list of buttons, which can be pulled 30 past its ends. A page can change
// it before it has buttons.
void CustomMenuPage::SetButtonsZone(int x, int y, int width, int height)
{
    if (width <= 0 || height <= 0)
        return;
    if (m_pZoneButtons == nullptr) {
        m_pZoneButtons = new LayeredWidget("LayeredWidget");
        m_pZoneButtons->SetParent(GetZoneVHCenter());
        m_pButtonsArea = new Widget("Widget");
        m_pButtonsArea->SetParent(m_pZoneButtons);
        m_pButtonsList = new CustomMenuScrollableContainer();
        m_pButtonsList->SetParent(m_pButtonsArea);
        m_pButtonsList->SetScrollElasticity(30, 30);
    }
    m_pZoneButtons->SetLayout(x, y, width, height);
    m_pButtonsArea->SetLayout(0, 0, width, height);
    m_pButtonsList->SetLayout(0, 0, width, height);
}

// 0x3b8224
void CustomMenuPage::SetTextZone(int x, int y, int width, int height)
{
    if (width <= 0 || height <= 0)
        return;
    m_pZoneText = new LayeredWidget("LayeredWidget");
    m_pZoneText->SetParent(GetZoneVHCenter());
    m_pZoneText->SetPosition(x, y);
    m_pZoneText->SetSize(width, height);
}

// 0x3b82f4
void CustomMenuPage::SetMenuLogoZone(int x, int y, int width, int height)
{
    if (width <= 0 || height <= 0)
        return;
    m_pZoneMenuLogo = new LayeredWidget("LayeredWidget");
    m_pZoneMenuLogo->SetParent(GetZoneVHCenter());
    m_pZoneMenuLogo->SetPosition(x, y);
    m_pZoneMenuLogo->SetSize(width, height);
}

// 0x3dc93c: once the buttons are there: their zone gets only as high as they are, and what is left is the logo's. That
// is below them or, in a wide page (where they go to the middle of their zone), left of them and below the game's logo.
void CustomMenuPage::CalculateMenuLogoZone()
{
    if (m_eBackground != BACKGROUND_MENU)
        return;
    int buttonsHeight = -GetButtonDistance();
    for (int i = 0; i < m_Buttons.Count(); i++) {
        if (m_Buttons[i] != nullptr)
            buttonsHeight = buttonsHeight + (m_Buttons[i]->m_Layout.bottom - m_Buttons[i]->m_Layout.top) + GetButtonDistance();
    }
    bool tall = m_Layout.right - m_Layout.left < m_Layout.bottom - m_Layout.top;
    nwRectT<int> zone(m_pZoneButtons->m_Layout);
    int zoneHeight = zone.bottom - zone.top;
    int y = zone.top;
    int logoLeft = zone.left;
    int logoRight = zone.right;
    int logoTop = zone.top + buttonsHeight;
    int logoBottom = m_pBackground->GetLayer("BORDER_TITLE_TOP_CENTER", 0)->GetPosY();
    if (!tall) {
        Layer *border = m_pBackground->GetLayer("BORDER_CENTER_LEFT", 0);
        Layer *logo = m_pBackground->GetLayer("MENU_GAME_TITLE_LOGO", 0);
        y = zone.top + (zoneHeight - buttonsHeight) / 2;
        logoLeft = border->GetPosX() + border->GetWidth();
        logoRight = zone.left;
        logoTop = logo->GetPosY() + logo->GetHeight();
    }
    if (buttonsHeight < zoneHeight) {
        m_pButtonsArea->SetLayout(0, 0, zone.right - zone.left, buttonsHeight);
        m_pButtonsList->SetSize(m_pButtonsList->m_Layout.right - m_pButtonsList->m_Layout.left, buttonsHeight);
        m_pZoneButtons->SetLayout(zone.left, y, zone.right - zone.left, buttonsHeight);
    } else if (m_Layout.right - m_Layout.left <= m_Layout.bottom - m_Layout.top) {
        return;
    }
    SetMenuLogoZone(logoLeft, logoTop, logoRight - logoLeft, logoBottom - logoTop);
}

// 0x3977b8: fills its zone, and starts to appear; not in a square page
void CustomMenuPage::SetMenuLogo(ImageData *image)
{
    if (m_pZoneMenuLogo == nullptr || m_Layout.bottom - m_Layout.top == m_Layout.right - m_Layout.left)
        return;
    ImageLayer *layer = m_pZoneMenuLogo->AddImageLayer("MENU_LOGO_LAYER", 0);
    layer->SetImageName(image->m_sSource.c_str());
    layer->SetTextureCoordinates(0, 0, image->m_iWidth.m_iValue, image->m_iHeight.m_iValue);
    layer->SetPaintMode(1);
    layer->SetLayout(0, 0, m_pZoneMenuLogo->m_Layout.right - m_pZoneMenuLogo->m_Layout.left,
                     m_pZoneMenuLogo->m_Layout.bottom - m_pZoneMenuLogo->m_Layout.top);
    m_LogoColor = Color(0xffffff);
    m_nLogoTime = 0;
    layer->SetColor(m_LogoColor);
}

// ---------------------------------------------------------------- buttons

// 0x3ea3b8, with CreateSimpleMenuButton (0x3e48a4) and CreatePopupMenuButton (0x3ea040): a pop-up's have no icon
CustomMenuButton *CustomMenuPage::AddSimpleMenuButton(const String &icon, const String &text, unsigned int action, int id, int position)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    bool popup = m_eBackground == BACKGROUND_POPUP;
    nwRectT<int> size = popup ? GetPopupButtonSize() : GetButtonSize();
    CustomMenuButton *button = new CustomMenuButton(icon, text, action, size.right - size.left, size.bottom - size.top,
        window->GetPooledSprite(ResourcesPool::SPRITE_MENU_BUTTON),
        popup ? nullptr : window->GetPooledSprite(ResourcesPool::SPRITE_MENU_ICONS));
    AddButton(button, id, position);
    return button;
}

// 0x3e59f0, with CreateOptionsMenuButton (0x3e5370)
CustomMenuButton *CustomMenuPage::AddOptionsMenuButton(const String &icon, const String &text,
                                                       const std::vector<CustomMenuButton::Option> &options, int current, int id,
                                                       int position)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    nwRectT<int> size = GetButtonSize();
    CustomMenuButton *button = new CustomMenuButton(icon, text, 0, size.right - size.left, size.bottom - size.top,
        window->GetPooledSprite(ResourcesPool::SPRITE_MENU_BUTTON), window->GetPooledSprite(ResourcesPool::SPRITE_MENU_ICONS),
        options);
    button->SetCustomMenuButtonCurrentOption(current);
    AddButton(button, id, position);
    return button;
}

// 0x3e3fb0, with CreateNumericMenuButton (0x3e3d9c): its number is from 1 to the maximum
CustomMenuButton *CustomMenuPage::AddNumericMenuButton(const String &icon, const String &text, unsigned int action, int maximum,
                                                       int id, int position)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    nwRectT<int> size = GetButtonSize();
    CustomMenuButton *button = new CustomMenuButton(icon, text, action, size.right - size.left, size.bottom - size.top,
        window->GetPooledSprite(ResourcesPool::SPRITE_MENU_BUTTON), window->GetPooledSprite(ResourcesPool::SPRITE_MENU_ICONS),
        {}, maximum);
    AddButton(button, id, position);
    return button;
}

// 0x3dd9fc, with GetButtonPosition (0x3dd430): into the list, which grows for it. When the list is higher than its zone,
// the buttons get narrower to leave room for the scroll bar on both sides.
void CustomMenuPage::AddButton(CustomMenuButtonInterface *button, int id, int position)
{
    m_nButtons = m_nButtons + 1;
    int count = m_ButtonsById.Count();
    if (count <= id)
        m_ButtonsById.Resize(id + 1);
    for (int i = count; i <= id; i++)
        m_ButtonsById[i] = nullptr;
    m_ButtonsById[id] = button;
    count = m_Buttons.Count();
    if (count <= position)
        m_Buttons.Resize(position + 1);
    for (int i = count; i <= position; i++)
        m_Buttons[i] = nullptr;
    m_Buttons[position] = button;
    button->SetParent(m_pButtonsList);
    if (m_eBackground == BACKGROUND_POPUP) {
        AddPopupButton(button, position);
        return;
    }
    if (m_eBackground == BACKGROUND_TABLE) {    // 0x3e4dd0 (AddSimpleMenuButtonToTextArea)
        button->SetParent(m_pZoneText);
        int room = m_pZoneText->m_Layout.right - m_pZoneText->m_Layout.left;
        button->SetPosition((room - (button->m_Layout.right - button->m_Layout.left)) / 2, 0);
        return;
    }

    Widget *zone = GetZoneButtons();
    int zoneWidth = zone->m_Layout.right - zone->m_Layout.left;
    int zoneHeight = zone->m_Layout.bottom - zone->m_Layout.top;
    int listWidth = m_pButtonsList->m_Layout.right - m_pButtonsList->m_Layout.left;
    int bottom = GetButtonPositionY(position) + (button->m_Layout.bottom - button->m_Layout.top);
    if (m_pButtonsList->m_Layout.bottom - m_pButtonsList->m_Layout.top < bottom)
        m_pButtonsList->SetSize(listWidth, bottom);
    bool scrolls = zoneHeight < m_pButtonsList->m_Layout.bottom - m_pButtonsList->m_Layout.top;
    int width = zoneWidth - CustomMenuTextAppearance::GetCustomScrollBarSize() * 2;
    nwRectT<int> size = GetButtonSize();
    if (scrolls && width < size.right - size.left) {
        for (int i = 0; i < m_Buttons.Count(); i++) {
            if (m_Buttons[i] == nullptr)
                continue;
            m_Buttons[i]->SetSize(width, m_Buttons[i]->m_Layout.bottom - m_Buttons[i]->m_Layout.top);
            m_Buttons[i]->SetPosition((zoneWidth - width) / 2, m_Buttons[i]->m_Layout.top);
            m_Buttons[i]->RefreshButton();
        }
    }
    button->SetPosition((zoneWidth - (button->m_Layout.right - button->m_Layout.left)) / 2, GetButtonPositionY(position));
    for (int i = 0; scrolls && i < m_Buttons.Count(); i++) {
        if (m_Buttons[i] != nullptr)
            m_Buttons[i]->SetPosition(m_Buttons[i]->m_Layout.left, GetButtonPositionY(i));
    }
}

// parts of GetButtonPosition and AddButton in the game: in the middle of its column, or of the pop-up
void CustomMenuPage::AddPopupButton(CustomMenuButtonInterface *button, int position)
{
    int zoneWidth = m_pZoneButtons->m_Layout.right - m_pZoneButtons->m_Layout.left;
    int width = button->m_Layout.right - button->m_Layout.left;
    if (m_nColumns == 2)
        button->SetPosition(position * zoneWidth / 2 + (zoneWidth / 2 - width) / 2, 0);
    else
        button->SetPosition((zoneWidth - width) / 2, 0);
    CheckPopupButtons();
}

// 0x3dd75c: when a text needs more lines than its button has room for, all of them get wider, then higher together
void CustomMenuPage::CheckPopupButtons()
{
    nwRectT<int> size = GetPopupButtonSize();
    int listWidth = m_pButtonsList->m_Layout.right - m_pButtonsList->m_Layout.left;
    int listHeight = m_pButtonsList->m_Layout.bottom - m_pButtonsList->m_Layout.top;
    bool fits = true;
    for (int i = 0; i < m_Buttons.Count(); i++) {
        CustomMenuButton *button = (CustomMenuButton *)m_Buttons[i];
        if (button != nullptr)
            fits = fits && !button->GetMainTextIsMultiRow() && button->m_Layout.right - button->m_Layout.left <= size.right &&
                   button->m_Layout.bottom - button->m_Layout.top <= size.bottom;
    }
    if (fits)
        return;
    int width = (int)((float)listWidth * 0.4f);
    int height = size.bottom;
    for (int i = 0; i < m_Buttons.Count(); i++) {
        CustomMenuButtonInterface *button = m_Buttons[i];
        if (button == nullptr)
            continue;
        int wider = width - (button->m_Layout.right - button->m_Layout.left);
        button->SetPosition(button->m_Layout.left - wider / 2, button->m_Layout.top);
        button->SetSize(width, height);
        button->RefreshButton();
        if (height < button->m_Layout.bottom - button->m_Layout.top) {
            height = button->m_Layout.bottom - button->m_Layout.top;
            for (int j = 0; j < i; j++) {
                if (m_Buttons[j] != nullptr) {
                    m_Buttons[j]->SetSize(width, height);
                    m_Buttons[j]->RefreshButton();
                }
            }
        }
    }
    int missing = height - size.bottom;
    m_pButtonsList->SetSize(listWidth, listHeight + missing);
    GrowPopup(missing);
}

// part of GetButtonPosition in the game: below the buttons before it
int CustomMenuPage::GetButtonPositionY(int position)
{
    int y = 0;
    for (int i = 0; i < position; i++) {
        if (m_Buttons[i] != nullptr)
            y = y + (m_Buttons[i]->m_Layout.bottom - m_Buttons[i]->m_Layout.top) + GetButtonDistance();
    }
    return y;
}

// 0x35b708
void CustomMenuPage::SetCurrentButtonFocused(bool focused)
{
    CustomMenuButtonInterface *button = m_Buttons[m_nCurrentButton];
    if (button == nullptr)
        return;
    button->SetButtonFocused(focused);
    if (focused)
        Desktop::m_pInstance->SetFocus(button);
}

// 0x35b810: a button that is touched becomes the current one
void CustomMenuPage::SetCurrentButtonFocused(CustomMenuButtonInterface *button)
{
    int position = 0;
    while (position < m_Buttons.Count() && m_Buttons[position] != button)
        position++;
    if (position == m_Buttons.Count())
        return;
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    if (IsModal())
        ((CustomMenuPage *)window->GetGameInstance()->m_pCurrentPage)->SetCurrentButtonFocused(false);
    window->SetWasTouchLastInput(true);
    if (m_nButtons <= m_nCurrentButton)
        m_nCurrentButton = m_nButtons - 1;
    if (position != m_nCurrentButton)
        m_Buttons[m_nCurrentButton]->SetButtonFocused(false);
    m_nCurrentButton = position;
    ChangeCurrentMenuOptionId();
    button->SetButtonFocused(true);
}

// 0x2ca6f0: the number of the current button
void CustomMenuPage::ChangeCurrentMenuOptionId()
{
    for (int i = 0; i < m_ButtonsById.Count(); i++) {
        if (m_ButtonsById[i] != nullptr && m_ButtonsById[i] == m_Buttons[m_nCurrentButton]) {
            m_nCurrentButtonId = i;
            return;
        }
    }
}

// 0x2ca7fc: the current button from its number
void CustomMenuPage::ChangeCurrentMenuOption()
{
    for (int i = 0; i < m_Buttons.Count(); i++) {
        if (m_Buttons[i] != nullptr && m_Buttons[i] == m_ButtonsById[m_nCurrentButtonId]) {
            m_nCurrentButton = i;
            return;
        }
    }
}

// ---------------------------------------------------------------- sizes

// 0x3dc780: as wide as the buttons' zone, up to 30 letters O of the large font, and 4 and a half of them tall
nwRectT<int> CustomMenuPage::GetButtonSize()
{
    Widget *zone = GetZoneButtons();
    nwRectT<int> letter;
    PacManTEWindow::GetInstance()->GetPooledResourceFont(ResourcesPool::FONT_LARGE)->GetCharacterMetrics('O', &letter);
    int width = zone->m_Layout.right - zone->m_Layout.left;
    if ((letter.right - letter.left) * 30 < width)
        width = (letter.right - letter.left) * 30;
    return nwRectT<int>(0, 0, width, (int)((float)(letter.bottom - letter.top) * 4.5f));
}

// 0x3dd2c8: a third of the zone wide, up to 12 letters O of the large font
nwRectT<int> CustomMenuPage::GetPopupButtonSize()
{
    Widget *zone = GetZoneButtons();
    nwRectT<int> letter;
    PacManTEWindow::GetInstance()->GetPooledResourceFont(ResourcesPool::FONT_LARGE)->GetCharacterMetrics('O', &letter);
    int width = (zone->m_Layout.right - zone->m_Layout.left) / 3;
    if ((letter.right - letter.left) * 12 < width)
        width = (letter.right - letter.left) * 12;
    return nwRectT<int>(0, 0, width, (int)((float)(letter.bottom - letter.top) * 4.5f));
}

// 0x3dc90c
int CustomMenuPage::GetButtonDistance()
{
    nwRectT<int> button = GetButtonSize();
    return (button.bottom - button.top) / 20;
}

// 0x3dcd1c
int CustomMenuPage::GetMenuItemsDistance()
{
    nwRectT<int> button = GetButtonSize();
    return (button.bottom - button.top) / 20;
}

// ---------------------------------------------------------------- texts

// 0x3ebb94: a text by its key
RichTextWidget *CustomMenuPage::CreateStandardRichTextWidgetWithKey(const String &key, const nwRectT<int> &rect,
                                                                    const String &settingsKey,
                                                                    TextRenderer::_ETRHALLIGN align)
{
    StringUTF8 text;
    if (TextManager::m_pKernelModuleInst != nullptr)
        text = *TextManager::m_pKernelModuleInst->GetString(key);
    return CreateStandardRichTextWidgetWithValue(text, rect, settingsKey, align);
}

// 0x3eb604: a text in the font, colour and size of a settings text (a <font> tag), in a widget as wide as the
// rectangle and at least as tall as the text
RichTextWidget *CustomMenuPage::CreateStandardRichTextWidgetWithValue(const StringUTF8 &text, const nwRectT<int> &rect,
                                                                      const String &settingsKey,
                                                                      TextRenderer::_ETRHALLIGN align)
{
    StringUTF8 markup;
    if (TextManager::m_pKernelModuleInst != nullptr)
        markup = *TextManager::m_pKernelModuleInst->GetString(settingsKey) + text;
    RichTextWidget *widget = new RichTextWidget("RichTextWidget");
    widget->SetHAllign(align);
    widget->SetVAllign((TextRenderer::_ETRVALLIGN)2);
    widget->SetBkgColor(Color::TRANSPARENCY);
    widget->SetReceiveInput(false);
    widget->SetPosition(rect.left, rect.top);
    widget->SetSize(rect.right - rect.left, rect.bottom - rect.top);
    widget->BuildRTObject(markup.c_str());
    int textHeight = widget->m_Bounds.bottom - widget->m_Bounds.top;
    if (widget->m_Layout.bottom - widget->m_Layout.top < textHeight)
        widget->SetSize(widget->m_Layout.right - widget->m_Layout.left, textHeight);
    return widget;
}

// ---------------------------------------------------------------- settings

// 0x2ca4a8
void CustomMenuPage::SetSuportsAnimations(bool supports)
{
    m_bSupportsAnimations = supports;
}

// 0x2ca4b0
bool CustomMenuPage::DoesSuportAnimations()
{
    return m_bSupportsAnimations;
}

// 0x2ca4b8
void CustomMenuPage::SetSuportsAds(bool supports)
{
    m_bSupportsAds = supports;
}

// 0x2ca4c0
bool CustomMenuPage::DoesSuportAds()
{
    return m_bSupportsAds;
}
