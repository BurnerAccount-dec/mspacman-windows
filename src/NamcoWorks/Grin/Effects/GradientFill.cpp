// NamcoWorks::Grin::Effects::GradientFill, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Effects/GradientFill.h"
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/System/Rendering/Renderer.h"

namespace NamcoWorks { namespace Grin { namespace Effects {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;
using System::Rendering::Renderer;

ClassDesc *GradientFill::CD;

// 0x3949e8
GradientFill::GradientFill()
{
    GradientFill::DoAddProperties();
    m_bActive = false;
}

// 0x394abc
void *GradientFill::InstantiateClass()
{
    return new GradientFill();
}

// 0x2b381c
ClassDesc *GradientFill::GetCD()
{
    return CD;
}

// 0x3631d8
bool GradientFill::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3588c8
bool GradientFill::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35de90
GradientFill::~GradientFill()
{
}

// 0x327f28
String GradientFill::GetDescription()
{
    return String("Gradient Fill");
}

// 0x2d76d8: any change; the fill is only drawn when a corner is not white
void GradientFill::OnPropertyChanged(nw_property *)
{
    bool active;
    if (!m_cTopLeftColor.m_Value.IsWhite() || !m_cTopRightColor.m_Value.IsWhite() || !m_cBottomRightColor.m_Value.IsWhite()) {
        active = true;
    } else {
        active = !m_cBottomLeftColor.m_Value.IsWhite();
    }
    m_bActive = active;
}

// 0x394950
void GradientFill::DoAddProperties()
{
    nwObject::DoAddProperties();
    AddCategory("Corner colors");
    AddProperty("Top left", "m_cTopLeftColor", &m_cTopLeftColor);
    AddProperty("Top right", "m_cTopRightColor", &m_cTopRightColor);
    AddProperty("Bottom right", "m_cBottomRightColor", &m_cBottomRightColor);
    AddProperty("Bottom left", "m_cBottomLeftColor", &m_cBottomLeftColor);
}

// 0x31a394: over the widget's size, from its corner
void GradientFill::Begin(Renderer *renderer, Widget *widget)
{
    if (m_bActive) {
        renderer->SetRasterFillMode(System::Rendering::RASTER_FILL_GRADIENT);
        renderer->SetRasterGradientRect(0, 0, widget->m_Layout.right - widget->m_Layout.left,
                                        widget->m_Layout.bottom - widget->m_Layout.top);
        Color topLeft = (Color)m_cTopLeftColor;
        Color topRight = (Color)m_cTopRightColor;
        Color bottomRight = (Color)m_cBottomRightColor;
        Color bottomLeft = (Color)m_cBottomLeftColor;
        renderer->SetRasterGradientColors(topLeft, topRight, bottomRight, bottomLeft);
    }
}

// 0x30c9d0
void GradientFill::End(Renderer *renderer)
{
    if (m_bActive) {
        renderer->SetRasterFillMode(System::Rendering::RASTER_FILL_PLAIN);
    }
}

} } }
