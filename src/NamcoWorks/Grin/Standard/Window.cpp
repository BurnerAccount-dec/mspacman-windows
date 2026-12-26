// NamcoWorks::Grin::Standard::Window, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Standard/Window.h"
#include "NamcoWorks/Grin/Standard/SizeWidget.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/Grin/Layers/NineGridLayer.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Text/TextRenderer.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using System::Kernel::Root;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Rendering::Renderer;
using System::Text::TextRenderer;

ClassDesc *Window::CD;

// 0x3bbdd4: white with black text, at least 128 by 128, with a 2 pixel client border, the first system font, a
// title, and background and title nine-grid layers cut from the default skin
Window::Window(const char *name) : LayeredWidget(name)
{
    m_HideButton.bottom = 0;
    m_HideButton.right = 0;
    m_HideButton.top = 0;
    m_HideButton.left = 0;
    m_MenuButton.bottom = 0;
    m_MenuButton.right = 0;
    m_MenuButton.top = 0;
    m_MenuButton.left = 0;
    m_sCaption = GetDescription();
    m_Bits.m_Bytes[0] |= 4;
    m_Bits.m_Bytes[1] |= 1;
    LayeredWidget::DoAddProperties();
    m_i1e8 = 10;
    unsigned char white[4] = {0xff, 0xff, 0xff, 0xff};
    m_bCentered = false;
    m_pResizeWidget = nullptr;
    m_pMoveWidget = nullptr;
    Color background(white[0], white[1], white[2], white[3]);
    SetBkgColor(background);
    SetTxtColor(Color::BLACK);
    InitDefaultStateLayers();
    CreateNineGridLayers("Background;Title", 0);
    int index = 0;
    Layers::NineGridLayer *layer = (Layers::NineGridLayer *)GetLayer(index, 0);
    layer->SetImageName("");
    layer->SetTextureCoordinates(0x93, 0x83, 0xef, 0xa8);
    layer->SetOffsets(10, 10, 10, 10);
    layer->SetBorderLeftRightRepeated(true);
    layer->SetBorderTopBottomRepeated(true);
    layer->SetBackgroundRepeated(true);
    layer->SetColor(Color(Color::WHITE));
    index = 1;
    layer = (Layers::NineGridLayer *)GetLayer(index, 0);
    layer->SetImageName("");
    layer->SetTextureCoordinates(0x93, 0x46, 0xef, 0x12);
    layer->SetOffsets(5, 5, 0, 0);
    layer->SetLayout(0, 0, 100, 0x12);
    m_iTitleHeight = 0;
    int left = 2, top = 2, right = 2, bottom = 2;
    SetClientOffsets(left, top, right, bottom);
    SetSystemFontIndex(0);
    SetMinimumSize(0x80, 0x80);
}

// 0x3bc5fc
void *Window::InstantiateClass()
{
    return new Window("Window");
}

// 0x2b35a8
ClassDesc *Window::GetCD()
{
    return CD;
}

// 0x3628ac
bool Window::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3561d0
bool Window::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b72c0
Window::~Window()
{
}

// 0x32e6c8
String Window::GetDescription()
{
    return Widget::GetDescription();
}

// 0x3b1f84: the move and resize handles come and go with flags 0 and 1; a modal window hidden stops being modal; a
// window not drawn into a texture is redrawn
int Window::OnUpdate(long long ticks)
{
    LayeredWidget::OnUpdate(ticks);
    if ((m_Bits.m_Bytes[0] >> 1 & 1) != 0 && m_pResizeWidget == nullptr) {
        m_pResizeWidget = new SizeWidget("SizeWidget");
        m_pResizeWidget->SetOwner(this);
    }
    if ((m_Bits.m_Bytes[0] >> 1 & 1) == 0 && m_pResizeWidget != nullptr) {
        delete m_pResizeWidget;
        m_pResizeWidget = nullptr;
    }
    if ((m_Bits.m_Bytes[0] & 1) != 0 && m_pMoveWidget == nullptr) {
        m_pMoveWidget = new SizeWidget("SizeWidget");
        m_pMoveWidget->SetOwner(this);
        int style = 1;
        m_pMoveWidget->SetStyle(style);
    }
    if ((m_Bits.m_Bytes[0] & 1) == 0 && m_pMoveWidget != nullptr) {
        delete m_pMoveWidget;
        m_pMoveWidget = nullptr;
    }
    if (this == Desktop::m_pInstance->GetModalWidget() && !IsVisible()) {
        Desktop::m_pInstance->ShowModal(nullptr, nullptr);
    }
    if (m_pPrerendered == nullptr) {
        InvalidatePixels();
    }
    return 0;
}

// 0x38b3e4: a press on the hide button closes a modal window (code 0) and hides another; one on the menu button is
// the back button
bool Window::OnTouch(TouchOutputEvent *event)
{
    if (event->m_eType != 0) {
        return Widget::OnTouch(event);
    }
    short y = event->m_iY;
    short x = event->m_iX;
    int py = (int)y;
    if (m_HideButton.Contains((int)x, py)) {
        Widget *modal = Desktop::m_pInstance->GetModalWidget();
        if (modal == this) {
            Close(0);
            return true;
        }
        Hide();
        return true;
    }
    py = (int)y;
    if (!m_MenuButton.Contains((int)x, py)) {
        return false;
    }
    OnBackButtonPressed();
    return true;
}

// 0x2b6cac: nothing
void Window::OnPostPaint(Renderer *, Appearance *)
{
}

// 0x2b6cb0: nothing
void Window::OnBackButtonPressed()
{
}

// 0x2ded70: the window an item belongs to (through its owners) is in front when it is modal, or, with no modal
// widget, when it is the last window among its parent's children and shown, or has flag 3
bool Window::IsFrontWindow()
{
    Container *window = this;
    while (window->GetParent() == nullptr) {
        window = window->GetOwner();
        if (window == nullptr) {
            return true;
        }
        if (!window->IsKindOf(CD)) {
            return true;
        }
    }
    if (window == Desktop::m_pInstance->GetModalWidget()) {
        return true;
    }
    if (Desktop::m_pInstance->GetModalWidget() != nullptr) {
        return false;
    }
    int last = window->GetParent()->GetChildren().m_nCount - 1;
    Container *front = nullptr;
    for (int i = last; -1 < i; i--) {
        Container *child = window->GetParent()->GetChildren()[i];
        if (child->IsKindOf(CD)) {
            front = window->GetParent()->GetChildren()[i];
            break;
        }
    }
    if (front == window && ((Window *)window)->m_bVisible) {
        return true;
    }
    return (window->m_Bits.m_Bytes[0] >> 3 & 1) != 0;
}

// 0x2deea8: nothing
void Window::InitWidgets()
{
}

// 0x30c2f0: an arrow at the title bar's right end, in half the text colour, untextured; its square is kept for touches
void Window::DrawHideButton(Renderer *renderer, Appearance *appearance, int size)
{
    Color colour(*GetTxtColor());
    colour.a = colour.a >> 1;
    renderer->SetColor(colour);
    int unit = 0;
    renderer->SetTexture(unit, nullptr);
    appearance->DrawMenuArrow(renderer, (m_Layout.right - m_Layout.left) - size, size / 3, size / 2, size / 3, true, false, false, false);
    m_HideButton.top = 0;
    m_HideButton.bottom = size;
    m_HideButton.right = m_Layout.right - m_Layout.left;
    m_HideButton.left = (m_Layout.right - m_Layout.left) - size;
}

// 0x347cf4: shown, in front, the desktop's active window, then told and redrawn
void Window::Activate()
{
    Widget::Activate();
    Show(true);
    BringToFront();
    Desktop::m_pInstance->SetActiveWindow(this);
    m_OnActivate.DoHandle();
    InvalidatePixels();
}

// 0x35c868: a modal window is hidden; the code is broadcast (9000)
void Window::Close(int code)
{
    if (this == Desktop::m_pInstance->GetModalWidget()) {
        Hide();
    }
    if (Root::Events() != nullptr) {
        Root::Events()->BroadcastEvent(new WidgetEvent(this, WidgetEvent::EVENT_CLOSED, (long long)code));
    }
}

// 0x38c4b4: in the middle of its parent (or the desktop), and kept there
void Window::Center()
{
    Widget *parent = Desktop::m_pInstance;
    if (GetParent() != nullptr) {
        parent = (Widget *)GetParent();
    }
    SetPosition(((parent->m_Layout.right - parent->m_Layout.left) - (m_Layout.right - m_Layout.left)) / 2,
                ((parent->m_Layout.bottom - parent->m_Layout.top) - (m_Layout.bottom - m_Layout.top)) / 2);
    m_bCentered = true;
}

// 0x38c548
void Window::OnParentResized()
{
    if (m_bCentered) {
        Center();
    }
}

// 0x393c40: the background (its layer or the appearance's); with a title (flag 8) and not full screen, a title bar the
// font's height plus 4 (the client area moved under it once), the caption centred in it (cut with "..." to fit), the
// hide button, and with flag 9 the menu button. The buttons' squares are cleared without a title.
void Window::OnPaint(Renderer *renderer, Appearance *appearance)
{
    renderer->PushColor();
    renderer->SetColor(*GetBkgColor());
    Layers::Layer *background;
    if (GetLayersCount(0) < 1 || (background = GetLayer("Background", 0)) == nullptr) {
        appearance->DrawWindowBackground(renderer, 0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top, (Appearance::StyleFlags_t)0x66);
    } else {
        background->SetLayout((System::Reflection::nwObject *)this);
        background->Paint(renderer);
    }
    if ((m_Bits.m_Bytes[1] & 1) == 0 || this == Desktop::m_pInstance->GetFullScreen()) {
        m_HideButton.left = 0;
        m_HideButton.top = 0;
        m_HideButton.right = 0;
        m_HideButton.bottom = 0;
        m_MenuButton.left = 0;
        m_MenuButton.top = 0;
        m_MenuButton.right = 0;
        m_MenuButton.bottom = 0;
    } else {
        TextRenderer text(GetFont(), 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
        int fontHeight = text.GetFontHeight();
        int height = fontHeight + 4;
        if (m_iTitleHeight != height) {
            nwRectT<int> client = GetClientRect();
            int left = 2, top = fontHeight + 6, right = 2, bottom = 2;
            SetClientOffsets(left, top, right, bottom);
            int width = client.right - client.left;
            int clientHeight = client.bottom - client.top;
            SetClientSize(width, clientHeight);
            m_iTitleHeight = height;
        }
        if (GetLayer("Title", 0) == nullptr) {
            Color colour(*GetBkgColor());
            colour.a = colour.a / 3;
            renderer->SetColor(colour);
            appearance->DrawWindowTitleBar(renderer, 2, 2, (m_Layout.right - m_Layout.left) - 2, fontHeight + 5, (Appearance::StyleFlags_t)0x66);
        } else {
            int index = 1;
            GetLayer(index, 0)->SetLayout(0, 0, m_Layout.right - m_Layout.left, -1);
            index = 1;
            GetLayer(index, 0)->Paint(renderer);
        }
        String caption(m_sCaption.m_sValue.c_str());
        int length = text.GetTextLength(caption);
        if ((m_Layout.right - m_Layout.left) - 0x27 <= length) {
            text.ModifyStringToFit((char *)caption.c_str(), (m_Layout.right - m_Layout.left) - 0x28);
            length = text.GetTextLength(caption);
        }
        int left = m_Layout.left;
        int right = m_Layout.right;
        int lineHeight = text.GetFontHeight();
        text.m_Color = *GetTxtColor();
        text.DrawStringLite(caption.c_str(), ((right - left) - length) / 2, (height - lineHeight) / 2, 0, 0x10001);
        DrawHideButton(renderer, appearance, height);
        if (0 < height && (m_Bits.m_Bytes[1] >> 1 & 1) != 0) {
            Color colour(*GetTxtColor());
            colour.a = colour.a >> 1;
            renderer->SetColor(colour);
            appearance->DrawMenuArrow(renderer, height / 3, height >> 2, height / 3, height >> 1, false, false, true, false);
            m_MenuButton.left = 0;
            m_MenuButton.top = 0;
            m_MenuButton.right = height;
            m_MenuButton.bottom = height;
        }
    }
    renderer->PopColor();
}

// 0x394170: unless full screen, the shadow (its layer, or the appearance's window glow in 0.45 of the background
// colour, 20 pixels out to the left and up and 7 and 4 past the other sides)
void Window::OnPrePaint(Renderer *renderer, Appearance *appearance)
{
    if (this == Desktop::m_pInstance->GetFullScreen()) {
        return;
    }
    Layers::Layer *shadow = GetLayer("Shadow", 0);
    if (shadow == nullptr) {
        renderer->PushColor();
        Color colour = *GetBkgColor() * 0.45f;
        renderer->SetColor(colour);
        appearance->DrawWindowGlow(renderer, -0x14, -0x13, (m_Layout.right - m_Layout.left) + 0x1b, (m_Layout.bottom - m_Layout.top) + 0x17, (Appearance::StyleFlags_t)0x66);
        renderer->PopColor();
    } else {
        shadow->SetLayout((System::Reflection::nwObject *)this);
        shadow->Paint(renderer);
    }
}

} } }
