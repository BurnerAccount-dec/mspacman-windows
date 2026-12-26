// NamcoWorks::Grin::Standard::Frame, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Standard/Frame.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/System/Rendering/Renderer.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Rendering::Renderer;

ClassDesc *Frame::CD;

// 0x3b2aa8: white with black text, 100 by 100, captioned with its description
Frame::Frame(const char *name) : Widget(name)
{
    m_sCaption = GetDescription();
    unsigned char white[4] = {0xff, 0xff, 0xff, 0xff};
    Color background(white[0], white[1], white[2], white[3]);
    SetBkgColor(background);
    SetTxtColor(Color::BLACK);
    SetSize(100, 100);
    Widget::DoAddProperties();
}

// 0x3b2bc8
void *Frame::InstantiateClass()
{
    return new Frame("Frame");
}

// 0x2b3650
ClassDesc *Frame::GetCD()
{
    return CD;
}

// 0x362d20
bool Frame::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355758
bool Frame::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b12b4
Frame::~Frame()
{
}

// 0x32e5c8
String Frame::GetDescription()
{
    return Widget::GetDescription();
}

// 0x3921f0: the widget's
int Frame::OnUpdate(long long ticks)
{
    return Widget::OnUpdate(ticks);
}

// 0x2b6bb8: nothing; the frame is drawn before
void Frame::OnPaint(Renderer *, Appearance *)
{
}

// 0x342758: the frame's background in the background colour, its border in 0.4 of it
void Frame::OnPrePaint(Renderer *renderer, Appearance *appearance)
{
    int left = 0;
    int top = 0;
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    nwRectT<int> rect(left, top, width, height);
    int dx = 5;
    int dy = 5;
    rect.Inflate(dx, dy);
    renderer->PushColor();
    renderer->SetColor(*GetBkgColor());
    appearance->DrawFrameBackground(renderer, rect.left, rect.top, rect.right, rect.bottom);
    Color border = *GetBkgColor() * 0.4f;
    renderer->SetColor(border);
    appearance->DrawFrameBorder(renderer, rect.left, rect.top, rect.right, rect.bottom);
    renderer->PopColor();
}

// 0x2c1be8
void Frame::OnResize()
{
    Widget::OnResize();
    InvalidatePixels();
}

} } }
