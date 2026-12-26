// CustomMenuButton, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CustomMenuButton.h"
#include "Game/CustomMenuPage.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/DynamicLayout.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Layers/NineGridLayer.h"
#include "NamcoWorks/Grin/Standard/Button.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Text/TextManager.h"

using NamcoWorks::Grin::LayeredWidget;
using NamcoWorks::Grin::Widget;
using NamcoWorks::Grin::Layers::ImageLayer;
using NamcoWorks::Grin::Layers::NineGridLayer;
using NamcoWorks::Grin::Standard::Button;
using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::System::Events::EventHandlerClass;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Text::TextManager;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;

ClassDesc *CustomMenuButtonInterface::CD;
ClassDesc *CustomMenuButton::CD;

// 0x3ba2ec
CustomMenuButtonInterface::CustomMenuButtonInterface() : LayeredWidget("LayeredWidget")
{
}

// 0x2b391c
ClassDesc *CustomMenuButtonInterface::GetCD()
{
    return CD;
}

// 0x357428
bool CustomMenuButtonInterface::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x356338
bool CustomMenuButtonInterface::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// no function of its own in the game
static void AddHandler(NamcoWorks::System::Events::EventHandlers &handlers, void *object, void (*function)(void *, void *))
{
    EventHandlerClass *handler = new EventHandlerClass();
    handler->SetNull();
    handler->m_pObject = object;
    handler->m_pfnHandle1 = function;
    handlers += handler;
}

// 0x3e9c40, with Init (0x3e24ac): each of the two moves of a button let go is shown for a tenth of a second
CustomMenuButton::CustomMenuButton(const String &icon, const String &text, unsigned int action, int width, int height,
                                   MomongaSprite *frameSprite, MomongaSprite *iconSprite,
                                   const std::vector<Option> &options, int maximum)
    : m_pFrameSprite(frameSprite), m_pIconSprite(iconSprite), m_sIcon(icon), m_pToggle(nullptr),
      m_pRightArrow(nullptr), m_pLeftArrow(nullptr), m_pButton(nullptr),
      m_Options(options), m_nCurrentOption(0), m_sText(text), m_pText(nullptr), m_pOptionText(nullptr), m_uAction(action),
      m_bTwoRows(false), m_nTextTop(0), m_nTextHeight(0), m_nOptionTop(0), m_nOptionHeight(0),
      m_nMaximum(maximum), m_nNumberWidth(0)
{
    SetSize(width, height);
    m_pButton = new Button(false);
    m_pButton->SetParent(this);
    if (!IsNumericButton())
        AddHandler(m_pButton->m_OnRelease, this, OnReleased);
    AddHandler(m_pButton->m_OnPress, this, OnPressed);
    if (IsOptionsButton()) {
        m_pToggle = new LayeredWidget("LayeredWidget");
        m_pToggle->SetReceiveInput(false);
        m_pToggle->SetParent(this);
        m_pOptionText = MakeTextWidget(TextRenderer::TRHALLIGN_RIGHT);
        m_pOptionText->SetParent(this);
    }
    if (IsNumericButton()) {
        m_pLeftArrow = MakeArrow(OnLeftArrowReleased);
        m_pRightArrow = MakeArrow(OnReleased);
        m_pOptionText = MakeTextWidget(TextRenderer::TRHALLIGN_CENTER);
        m_pOptionText->SetParent(this);
        m_pOptionText->SetSize(width, height);
        SetNumberText(2000);        // the widest there is room for
        m_nNumberWidth = m_pOptionText->m_Bounds.right - m_pOptionText->m_Bounds.left;
        SetCustomMenuButtonCurrentOption(1);
    }
    m_pText = MakeTextWidget(iconSprite != nullptr ? TextRenderer::TRHALLIGN_LEFT : TextRenderer::TRHALLIGN_CENTER);
    m_pText->SetParent(this);
    RefreshButton();
    m_pButton->SetStateExpireTime(Button::STATE_ACTIVATED_TO_IDLE, 100);
    m_pButton->SetStateExpireTime(Button::STATE_FOCUSED_TO_ACTIVATED, 100);
}

// part of Init (0x3e24ac)
Button *CustomMenuButton::MakeArrow(void (*onReleased)(void *, void *))
{
    Button *arrow = new Button(false);
    arrow->SetParent(this);
    AddHandler(arrow->m_OnRelease, this, onReleased);
    AddHandler(arrow->m_OnPress, this, OnPressed);
    arrow->SetStateExpireTime(Button::STATE_ACTIVATED_TO_IDLE, 100);
    arrow->SetStateExpireTime(Button::STATE_FOCUSED_TO_ACTIVATED, 100);
    return arrow;
}

// 0x2b392c
ClassDesc *CustomMenuButton::GetCD()
{
    return CD;
}

// 0x3648c0
bool CustomMenuButton::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3562f0
bool CustomMenuButton::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x38aad8
bool CustomMenuButton::OnTouch(TouchOutputEvent *event)
{
    return IsEnabled() && Widget::OnTouch(event);
}

// 0x3e22f8
void CustomMenuButton::RefreshButton()
{
    m_bTwoRows = false;
    m_pButton->SetLayout(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
    UpdateFrame();
    UpdateText();
    if (IsOptionsButton())
        UpdateOptions();
    if (IsNumericButton())
        UpdateNumber();
    UpdateIcon();
    if (IsOptionsButton())
        UpdateToggle();
    if (IsNumericButton()) {
        UpdateArrow(m_pLeftArrow, GetLeftArrowPosition(), "arrow_idle_left", "arrow_focused_left");
        UpdateArrow(m_pRightArrow, GetRightArrowPosition(), "arrow_idle_right", "arrow_focused_right");
    }
}

// 0x2dc690: a button that lost it goes back to idle
void CustomMenuButton::SetButtonFocused(bool focused)
{
    if (focused)
        m_pButton->SwitchToState(Button::STATE_FOCUSED);
    else if (m_pButton->m_uCurrentState != Button::STATE_IDLE && m_pButton->m_uCurrentState != Button::STATE_FOCUSED_TO_IDLE)
        m_pButton->SwitchToState(Button::STATE_FOCUSED_TO_IDLE);
}

// 0x2dc6bc
void CustomMenuButton::SetButtonSelected()
{
    m_pButton->SwitchToState(Button::STATE_FOCUSED_TO_ACTIVATED);
}

// 0x2ca488
Button *CustomMenuButton::GetMainButton()
{
    return m_pButton;
}

// 0x318360
bool CustomMenuButton::GetMainTextIsMultiRow()
{
    return (m_pText->m_Layout.bottom - m_pText->m_Layout.top) / 2 < m_pText->m_Bounds.bottom - m_pText->m_Bounds.top;
}

// 0x3847a0. (The game also plays the button's sound, and counts the press when it has a name for that.)
void CustomMenuButton::DoActionId(int action)
{
    ((CustomMenuPage *)GetParentOfType(CustomMenuPage::CD))->DoAction((unsigned int)action);
}

// 0x35ba04
void CustomMenuButton::OnPressed(void *self, void *)
{
    CustomMenuButton *button = (CustomMenuButton *)self;
    ((CustomMenuPage *)button->GetParentOfType(CustomMenuPage::CD))->SetCurrentButtonFocused(button);
}

// 0x3e0c20: for a button with a number, of its right arrow
void CustomMenuButton::OnReleased(void *self, void *)
{
    CustomMenuButton *button = (CustomMenuButton *)self;
    if (button->IsOptionsButton()) {
        button->SetCustomMenuButtonCurrentOption(button->m_nCurrentOption + 1);
        button->DoActionId((int)button->m_Options[button->m_nCurrentOption].action);
    } else if (button->IsNumericButton()) {
        button->ChangeNumber(1);
    } else {
        button->DoActionId((int)button->m_uAction);
    }
}

// 0x3e0e08
void CustomMenuButton::OnLeftArrowReleased(void *self, void *)
{
    ((CustomMenuButton *)self)->ChangeNumber(-1);
}

// parts of 0x3e0a20 and 0x3e0c28: past an end comes the other
void CustomMenuButton::ChangeNumber(int by)
{
    m_pButton->SwitchToState(Button::STATE_FOCUSED_TO_ACTIVATED);
    int number = m_nCurrentOption + by;
    SetCustomMenuButtonCurrentOption(m_nMaximum < number ? 1 : number < 1 ? m_nMaximum : number);
    DoActionId((int)m_uAction);
}

// 0x2ca404
bool CustomMenuButton::IsNumericButton()
{
    return 0 < m_nMaximum;
}

// 0x2ca3f4
bool CustomMenuButton::IsOptionsButton()
{
    return !m_Options.empty();
}

// 0x3e06e0: after the last option comes the first
void CustomMenuButton::SetCustomMenuButtonCurrentOption(int option)
{
    if (IsNumericButton()) {
        m_nCurrentOption = option;
        SetNumberText(option);
        return;
    }
    m_nCurrentOption = option % (int)m_Options.size();
    SetText(m_pOptionText, String(m_Options[m_nCurrentOption].text));
}

// ---------------------------------------------------------------- its parts

// 0x32983c
nwRectT<int> CustomMenuButton::GetPositionFromModule(const char *module)
{
    int index = m_pFrameSprite->GetModuleByName(module);
    return nwRectT<int>(m_pFrameSprite->m_pModuleX[index], m_pFrameSprite->m_pModuleY[index],
                        m_pFrameSprite->m_pModuleWidth[index], m_pFrameSprite->m_pModuleHeight[index]);
}

// 0x3298dc: at the left edge, with the margins the frame has in its sprite
nwRectT<int> CustomMenuButton::GetIconPosition()
{
    nwRectT<int> margin = GetPositionFromModule("edge_margin");
    int frameHeight = GetPositionFromModule("idle_downright").bottom - GetPositionFromModule("idle_upleft").top;
    int height = (margin.bottom - margin.top) + (m_Layout.bottom - m_Layout.top) - frameHeight;
    if (m_pIconSprite == nullptr)
        return nwRectT<int>(0, margin.top, 0, height);
    int iconWidth = m_pIconSprite->m_pModuleWidth[m_pIconSprite->GetModuleByName(m_sIcon.c_str())];
    return nwRectT<int>(margin.right - margin.left, margin.top, iconWidth, height);
}

// 0x329aac: the rest of the width, a margin away from the icon and the right edge
nwRectT<int> CustomMenuButton::GetMainTextPosition()
{
    nwRectT<int> margin = GetPositionFromModule("edge_margin");
    nwRectT<int> icon = GetIconPosition();
    int edge = margin.right - margin.left;
    return nwRectT<int>(icon.right + edge, m_bTwoRows ? m_nTextTop : icon.top,
                        (m_Layout.right - m_Layout.left) - edge * 2 - icon.right,
                        m_bTwoRows ? m_nTextHeight : icon.bottom - icon.top);
}

// 0x329c34: up to the sign at the right
nwRectT<int> CustomMenuButton::GetOptionsTextPosition()
{
    nwRectT<int> margin = GetPositionFromModule("edge_margin");
    nwRectT<int> icon = GetIconPosition();
    int edge = margin.right - margin.left;
    int toggleWidth = m_pIconSprite->m_pModuleWidth[m_pIconSprite->GetModuleByName("toggle")];
    return nwRectT<int>(edge, m_bTwoRows ? m_nOptionTop : icon.top,
                        (m_Layout.right - m_Layout.left) - edge * 3 - toggleWidth,
                        m_bTwoRows ? m_nOptionHeight : icon.bottom - icon.top);
}

// 0x329df4, for an arrow: a margin away from the right edge
nwRectT<int> CustomMenuButton::GetRightArrowPosition()
{
    nwRectT<int> margin = GetPositionFromModule("edge_margin");
    nwRectT<int> icon = GetIconPosition();
    int width = m_pIconSprite->m_pModuleWidth[m_pIconSprite->GetModuleByName("arrow_idle_right")];
    return nwRectT<int>((m_Layout.right - m_Layout.left) - (margin.right - margin.left) - width, icon.top, width,
                        icon.bottom - icon.top);
}

// 0x32a03c
nwRectT<int> CustomMenuButton::GetNumericTextPosition()
{
    nwRectT<int> arrow = GetRightArrowPosition();
    return nwRectT<int>(arrow.left - m_nNumberWidth, arrow.top, m_nNumberWidth, arrow.bottom - arrow.top);
}

// 0x32a0a8: as wide as the other one
nwRectT<int> CustomMenuButton::GetLeftArrowPosition()
{
    nwRectT<int> arrow = GetRightArrowPosition();
    int width = arrow.right - arrow.left;
    return nwRectT<int>(arrow.left - m_nNumberWidth - width, arrow.top, width, arrow.bottom - arrow.top);
}

// part of 0x399624: the frame's corners, their middle stretched
void CustomMenuButton::UpdateFrameLayer(unsigned int state, const char *look)
{
    NineGridLayer *layer = (NineGridLayer *)m_pButton->GetLayer("BUTTON_NGL", state);
    if (layer == nullptr)
        layer = m_pButton->AddNineGridLayer("BUTTON_NGL", state);
    nwRectT<int> first = GetPositionFromModule((String(look) + String("_upleft")).c_str());
    nwRectT<int> last = GetPositionFromModule((String(look) + String("_downright")).c_str());
    layer->SetImageName(m_pFrameSprite->m_pImage->m_sSource.c_str());
    layer->SetTextureCoordinates(first.left, first.top, last.right - first.left, last.bottom - first.top);
    layer->SetOffsets(first.right - first.left, last.right - last.left, first.bottom - first.top, last.bottom - last.top);
    layer->SetScaleFromOnePixel(true);
    layer->CreateDynamicLayout()->SetDockFill();
}

// 0x399ae0
void CustomMenuButton::UpdateFrame()
{
    UpdateFrameLayer(Button::STATE_IDLE, "idle");
    UpdateFrameLayer(Button::STATE_DISABLED, "black_button");
    UpdateFrameLayer(Button::STATE_FOCUSED, "focused");
    UpdateFrameLayer(Button::STATE_ACTIVATED_TO_IDLE, "focused");
    UpdateFrameLayer(Button::STATE_FOCUSED_TO_ACTIVATED, "idle");
}

// 0x3b3a64 and 0x3e0320
RichTextWidget *CustomMenuButton::MakeTextWidget(TextRenderer::_ETRHALLIGN align)
{
    RichTextWidget *widget = new RichTextWidget("RichTextWidget");
    widget->SetHAllign(align);
    widget->SetVAllign(TextRenderer::TRVALLIGN_CENTER);
    widget->SetBkgColor(Color::TRANSPARENCY);
    widget->SetReceiveInput(false);
    return widget;
}

// 0x3dff64
void CustomMenuButton::SetText(RichTextWidget *widget, const String &key)
{
    StringUTF8 markup;
    TextManager *texts = TextManager::m_pKernelModuleInst;
    if (texts != nullptr)
        markup = *texts->GetString(String("BUTTON_TEXT_SETTINGS")) + *texts->GetString(key);
    widget->BuildRTObject(markup.c_str());
}

// 0x3e025c
void CustomMenuButton::SetNumberText(int number)
{
    StringUTF8 markup;
    TextManager *texts = TextManager::m_pKernelModuleInst;
    if (texts != nullptr)
        markup = *texts->GetString(String("BUTTON_TEXT_SETTINGS"));
    markup += StringUTF8(number);
    m_pOptionText->BuildRTObject(markup.c_str());
}

// part of CheckMultiRowMode (0x3e19b0): the least between the text and what is at its right
int CustomMenuButton::GetTextGap()
{
    nwRectT<int> margin = GetPositionFromModule("edge_margin");
    nwRectT<int> letter;
    PacManTEWindow::GetInstance()->GetPooledResourceFont(ResourcesPool::FONT_LARGE)->GetCharacterMetrics('O', &letter);
    int edge = margin.right - margin.left;
    return edge < letter.right - letter.left ? edge : letter.right - letter.left;
}

// 0x2ca3b4
void CustomMenuButton::Place(Widget *widget, const nwRectT<int> &rect)
{
    widget->SetLayout(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
}

// no function of its own in the game
void CustomMenuButton::Grow(int height)
{
    SetSize(m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top + height);
    m_pButton->SetLayout(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
}

// 0x3e0124, and part of CheckMultiRowMode (0x3e19b0): a text of more lines than fit makes the button taller
void CustomMenuButton::UpdateText()
{
    SetText(m_pText, m_sText);
    Place(m_pText, GetMainTextPosition());
    int missing = (m_pText->m_Bounds.bottom - m_pText->m_Bounds.top) - (m_pText->m_Layout.bottom - m_pText->m_Layout.top);
    if (0 < missing && !IsOptionsButton() && !IsNumericButton()) {
        Grow(missing);
        Place(m_pText, GetMainTextPosition());
    }
}

// 0x3e0438, and the rest of CheckMultiRowMode (0x3e19b0): where the longest option would touch the text, the options go
// into a row of their own below it, and the button gets as tall as that needs. (The game measures them in the widget's
// own font; here it is the one they are shown in.)
void CustomMenuButton::UpdateOptions()
{
    nwRectT<int> text(m_pText->m_Layout);
    nwRectT<int> textBounds(m_pText->m_Bounds);
    int textHeight = textBounds.bottom - textBounds.top;
    int placeHeight = text.bottom - text.top;
    Place(m_pOptionText, GetOptionsTextPosition());
    int optionsLeft = 0;
    int optionsHeight = 0;
    for (size_t i = 0; i < m_Options.size(); i++) {
        SetText(m_pOptionText, String(m_Options[i].text));
        const nwRectT<int> &bounds = m_pOptionText->m_Bounds;
        if (i == 0 || bounds.left < optionsLeft)
            optionsLeft = bounds.left;
        if (optionsHeight < bounds.bottom - bounds.top)
            optionsHeight = bounds.bottom - bounds.top;
    }
    SetText(m_pOptionText, String(m_Options[m_nCurrentOption].text));

    int missing;
    if (m_pOptionText->m_Layout.left + optionsLeft < text.left + textBounds.right + GetTextGap()) {
        m_bTwoRows = true;
        m_nTextTop = text.top;
        m_nTextHeight = textHeight;
        m_nOptionTop = text.top + textHeight;
        m_nOptionHeight = optionsHeight;
        missing = textHeight + optionsHeight - placeHeight;
        if (missing < 0) {
            m_nTextTop = m_nTextTop - missing / 4;
            m_nOptionTop = m_nOptionTop - missing / 2;
        }
    } else {
        missing = (textHeight < optionsHeight ? optionsHeight : textHeight) - placeHeight;
    }
    if (0 < missing)
        Grow(missing);
    Place(m_pText, GetMainTextPosition());
    Place(m_pOptionText, GetOptionsTextPosition());
}

// 0x3e0668, and the rest of CheckMultiRowMode (0x3e19b0): a text that would touch the left arrow breaks into lines before
// it, and the button gets as tall as they need
void CustomMenuButton::UpdateNumber()
{
    nwRectT<int> text(m_pText->m_Layout);
    int room = GetLeftArrowPosition().left - GetTextGap() - text.left;
    if (room < m_pText->m_Bounds.right)
        m_pText->SetLayout(text.left, text.top, room, text.bottom - text.top);
    int missing = (m_pText->m_Bounds.bottom - m_pText->m_Bounds.top) - (text.bottom - text.top);
    if (0 < missing) {
        Grow(missing);
        m_pText->SetSize(m_pText->m_Layout.right - m_pText->m_Layout.left, text.bottom - text.top + missing);
    }
    Place(m_pOptionText, GetNumericTextPosition());
}

// 0x397244, with UpdateCustomMenuButtonArrowLayer (0x39707c), for an arrow: its picture is in the middle of a square as
// high as the button, which takes the touches around it too
void CustomMenuButton::UpdateArrow(Button *arrow, const nwRectT<int> &place, const char *idle, const char *focused)
{
    int side = m_Layout.bottom - m_Layout.top;
    arrow->SetLayout((place.left + place.right) / 2 - side / 2, (place.top + place.bottom) / 2 - side / 2, side, side);
    static const int states[] = {Button::STATE_IDLE, Button::STATE_DISABLED, Button::STATE_FOCUSED,
                                 Button::STATE_ACTIVATED_TO_IDLE, Button::STATE_FOCUSED_TO_ACTIVATED};
    for (int state : states) {
        bool lit = state == Button::STATE_FOCUSED || state == Button::STATE_ACTIVATED_TO_IDLE;
        int module = m_pIconSprite->GetModuleByName(lit ? focused : idle);
        int width = m_pIconSprite->m_pModuleWidth[module];
        int height = m_pIconSprite->m_pModuleHeight[module];
        ImageLayer *layer = (ImageLayer *)arrow->GetLayer("BUTTON_AL", state);
        if (layer == nullptr)
            layer = arrow->AddImageLayer("BUTTON_AL", state);
        layer->SetImageName(m_pIconSprite->m_pImage->m_sSource.c_str());
        layer->SetTextureCoordinates(m_pIconSprite->m_pModuleX[module], m_pIconSprite->m_pModuleY[module], width, height);
        layer->SetPaintMode(1);
        layer->SetLayout(side / 2 - width / 2, side / 2 - height / 2, width, height);
    }
}

// 0x397244, with UpdateCustomMenuButtonArrowLayer (0x39707c), for the sign: at the right edge
void CustomMenuButton::UpdateToggle()
{
    int module = m_pIconSprite->GetModuleByName("toggle");
    int width = m_pIconSprite->m_pModuleWidth[module];
    int height = m_pIconSprite->m_pModuleHeight[module];
    nwRectT<int> margin = GetPositionFromModule("edge_margin");
    nwRectT<int> icon = GetIconPosition();
    ImageLayer *layer = (ImageLayer *)m_pToggle->GetLayer("BUTTON_AL", 0);
    if (layer == nullptr)
        layer = m_pToggle->AddImageLayer("BUTTON_AL", 0);
    layer->SetImageName(m_pIconSprite->m_pImage->m_sSource.c_str());
    layer->SetTextureCoordinates(m_pIconSprite->m_pModuleX[module], m_pIconSprite->m_pModuleY[module], width, height);
    layer->SetPaintMode(1);
    layer->SetLayout(0, 0, width, height);
    m_pToggle->SetLayout((m_Layout.right - m_Layout.left) - (margin.right - margin.left) - width,
                         icon.top + ((icon.bottom - icon.top) - height) / 2, width, height);
}

// 0x396908, with UpdateCustomMenuButtonIconLayer (0x3965e4): the icon in every state, in the middle of its place
void CustomMenuButton::UpdateIcon()
{
    static const unsigned int states[] = {Button::STATE_IDLE, Button::STATE_DISABLED, Button::STATE_FOCUSED,
                                          Button::STATE_ACTIVATED_TO_IDLE, Button::STATE_FOCUSED_TO_ACTIVATED};
    if (m_pIconSprite == nullptr)
        return;
    int module = m_pIconSprite->GetModuleByName(m_sIcon.c_str());
    int width = m_pIconSprite->m_pModuleWidth[module];
    int height = m_pIconSprite->m_pModuleHeight[module];
    nwRectT<int> place = GetIconPosition();
    for (unsigned int state : states) {
        ImageLayer *layer = (ImageLayer *)m_pButton->GetLayer("BUTTON_IL", state);
        if (layer == nullptr)
            layer = m_pButton->AddImageLayer("BUTTON_IL", state);
        layer->SetImageName(m_pIconSprite->m_pImage->m_sSource.c_str());
        layer->SetTextureCoordinates(m_pIconSprite->m_pModuleX[module], m_pIconSprite->m_pModuleY[module], width, height);
        layer->SetPaintMode(1);
        layer->SetLayout(place.left, place.top + ((place.bottom - place.top) - height) / 2, width, height);
    }
}
