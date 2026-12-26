// NamcoWorks::Grin::Standard::HyperLink, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Standard/HyperLink.h"
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Text/TextRenderer.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;
using System::Kernel::Root;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Rendering::Renderer;
using System::Text::TextRenderer;

ClassDesc *HyperLink::CD;

// 0x3b3250: not set by the game: the address and the scale (whatever operator new left): null and 0 here
HyperLink::HyperLink(const char *name) : Widget(name), m_szAddress(nullptr), m_fScaleX(0.0f), m_fScaleY(0.0f)
{
    SetCaption(StringUTF8("hyperlink"));
    m_bShowUnderline = true;
    m_bAutoSize = true;
    m_bPressed = false;
    m_b1ec = true;
    m_bSizePending = false;
    SetCursor(1);
    DoAddProperties();
}

// 0x3b3f38
void *HyperLink::InstantiateClass()
{
    return new HyperLink("HyperLink");
}

// 0x2b36e0
ClassDesc *HyperLink::GetCD()
{
    return CD;
}

// 0x362ce4
bool HyperLink::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355710
bool HyperLink::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b12dc
HyperLink::~HyperLink()
{
}

// 0x3283f4
String HyperLink::GetDescription()
{
    return String("GRIN HyperLink");
}

// 0x39b070
void HyperLink::DoAddProperties()
{
    Widget::DoAddProperties();
    AddCategory("Specific");
    AddProperty("Show underline", "m_bShowUnderline", &m_bShowUnderline);
    AddProperty("Auto size", "m_bAutoSize", &m_bAutoSize);
}

// 0x35c350: pressed by a down (or type 20), released by a let go, type 6 or type 21; a let go also broadcasts the
// selected event. Only a let go is taken.
bool HyperLink::OnTouch(TouchOutputEvent *event)
{
    if (event->m_eType == 0x14) {
        m_bPressed = true;
    }
    if (event->m_eType == 0x15) {
        m_bPressed = false;
    }
    if (event->m_eType == 0) {
        m_bPressed = true;
    }
    if (event->m_eType == 1 || event->m_eType == 6) {
        m_bPressed = false;
    }
    bool taken = false;
    if (event->m_eType == 1) {
        if (Root::Events() != nullptr) {
            Root::Events()->BroadcastEvent(new WidgetEvent(this, WidgetEvent::EVENT_SELECTED, (long long)&m_uidName));
        }
        taken = true;
    }
    return taken;
}

// 0x37fe74
void HyperLink::OnCaptionChanged()
{
    Widget::OnCaptionChanged();
    m_bSizePending = true;
}

// 0x411b40: the caption in the link's colour and scale over the whole widget; with auto size, the first paint after
// the caption changed sizes the widget to the caption. The underline is a line along the bottom.
void HyperLink::OnPaint(Renderer *renderer, Appearance *appearance)
{
    TextRenderer text(GetFont(), 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
    text.m_fScaleX = text.m_fBaseScaleX * m_fScaleX;
    text.m_fScaleY = text.m_fBaseScaleY * m_fScaleY;
    nwRectT<int> rect(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
    text.m_Color = m_Color;
    text.DrawString(&m_sCaption.m_sValue, rect, 0, nullptr);
    if (m_bSizePending && m_bAutoSize.m_iValue != 0) {
        int width = text.GetTextLength(m_sCaption.m_sValue.c_str());
        int height = text.GetFontHeight();
        SetSize(width, height);
        m_bSizePending = false;
    }
    if (m_bShowUnderline.m_iValue == 1 || m_bPressed) {
        renderer->PushColor();
        renderer->SetColor(m_Color);
        renderer->FillRect(0, (m_Layout.bottom - m_Layout.top) - 1, m_Layout.right - m_Layout.left, 1);
        renderer->PopColor();
    }
}

} } }
