// NamcoWorks::Grin::Standard::SizeWidget, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Standard/SizeWidget.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include <climits>

namespace NamcoWorks { namespace Grin { namespace Standard {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::nwRectT;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Rendering::Renderer;

ClassDesc *SizeWidget::CD;

// fcvtzs: a float to an int, saturating
static int ToInt(float value)
{
    if (value != value)
        return 0;
    if (value >= 2147483648.0f)
        return INT_MAX;
    if (value <= -2147483648.0f)
        return INT_MIN;
    return (int)value;
}

// 0x3b1efc: 20 by 20, resizing, with the resize cursor
SizeWidget::SizeWidget(const char *name) : Widget(name)
{
    SetSize(0x14, 0x14);
    int style = 0;
    SetStyle(style);
    m_Bits.m_Bytes[7] |= 0x20;
    SetCursor(6);
}

// 0x3b226c
void *SizeWidget::InstantiateClass()
{
    return new SizeWidget("SizeWidget");
}

// 0x2b6c48
ClassDesc *SizeWidget::GetCD()
{
    return CD;
}

// 0x362b04
bool SizeWidget::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3555a8
bool SizeWidget::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b17d0
SizeWidget::~SizeWidget()
{
}

// 0x38c2c0: in a parent, near its bottom right corner (1.2 times its size in from it, 1.5 for moving); owned, at the
// owner's bottom right corner (resizing) or above its top right corner (moving), behind it
int SizeWidget::OnUpdate(long long)
{
    Widget *parent = (Widget *)GetParent();
    if (parent != nullptr) {
        int style = GetStyle();
        float factor = 1.2f;
        if (style != 0) {
            factor = 1.5f;
        }
        SetPosition((parent->m_Layout.right - parent->m_Layout.left) - ToInt((float)(m_Layout.right - m_Layout.left) * factor),
                    (parent->m_Layout.bottom - parent->m_Layout.top) - ToInt((float)(m_Layout.bottom - m_Layout.top) * factor));
        return 0;
    }
    Widget *owner = (Widget *)GetOwner();
    if (owner == nullptr) {
        return 0;
    }
    int x, y;
    if (GetStyle() == 0) {
        nwRectT<int> layout = owner->GetLayout(nullptr);
        x = layout.right - ToInt((float)(m_Layout.right - m_Layout.left) * 1.03f);
        layout = owner->GetLayout(nullptr);
        y = layout.bottom - ToInt((float)(m_Layout.bottom - m_Layout.top) * 1.03f);
    } else {
        nwRectT<int> layout = owner->GetLayout(nullptr);
        x = layout.right - 3;
        layout = owner->GetLayout(nullptr);
        y = (layout.top - (m_Layout.bottom - m_Layout.top)) + 0xb;
    }
    SetPosition(x, y);
    MoveToBack();
    return 0;
}

// 0x38e110: a drag while it has the capture resizes or moves its parent (or owner) by the move
bool SizeWidget::OnTouch(TouchOutputEvent *event)
{
    bool capture = HasCapture();
    if (!capture || event->m_eType != 2) {
        return false;
    }
    Widget *widget = (Widget *)GetParent();
    if (widget == nullptr && (widget = (Widget *)GetOwner()) == nullptr) {
        return false;
    }
    if (GetStyle() == 0) {
        widget->SetSize(((widget->m_Layout.right - widget->m_Layout.left) + (int)event->m_iX) - (int)event->m_iLastX,
                        ((widget->m_Layout.bottom - widget->m_Layout.top) + (int)event->m_iY) - (int)event->m_iLastY);
    } else {
        nwRectT<int> layout = widget->GetLayout(nullptr);
        int x = ((int)event->m_iX + layout.left) - (int)event->m_iLastX;
        layout = widget->GetLayout(nullptr);
        widget->SetPosition(x, ((int)event->m_iY + layout.top) - (int)event->m_iLastY);
    }
    return capture;
}

// 0x343024: the resize icon in a third of the window's text colour, or the move icon in its background colour
void SizeWidget::OnPaint(Renderer *renderer, Appearance *appearance)
{
    renderer->PushColor();
    Widget *window = (Widget *)GetParent();
    if (window == nullptr) {
        window = (Widget *)GetOwner();
    }
    if (GetStyle() == 0) {
        Color colour(*window->GetTxtColor());
        colour.a = colour.a / 3;
        renderer->SetColor(colour);
        appearance->DrawResizeIcon(renderer, (m_Layout.right - m_Layout.left) + 1, (m_Layout.bottom - m_Layout.top) + 1);
    } else {
        Color colour(*window->GetBkgColor());
        renderer->SetColor(colour);
        appearance->DrawMoveIcon(renderer, 0, 0);
    }
    renderer->PopColor();
}

} } }
