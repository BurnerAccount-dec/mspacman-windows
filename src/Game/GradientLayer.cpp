// GradientLayer, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/GradientLayer.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Rendering/Renderer.h"

using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Color;

ClassDesc *GradientLayer::CD;

// 0x394ef8
GradientLayer::GradientLayer()
    : m_TopLeft(Color::TRANSPARENCY), m_TopRight(Color::TRANSPARENCY), m_BottomLeft(Color::TRANSPARENCY),
      m_BottomRight(Color::TRANSPARENCY)
{
}

// 0x394ff8
GradientLayer::GradientLayer(Color topLeft, Color topRight, Color bottomLeft, Color bottomRight)
    : m_TopLeft(topLeft), m_TopRight(topRight), m_BottomLeft(bottomLeft), m_BottomRight(bottomRight)
{
}

// 0x394fb4
void *GradientLayer::InstantiateClass()
{
    return new GradientLayer();
}

// 0x2b39bc
ClassDesc *GradientLayer::GetCD()
{
    return CD;
}

// 0x363b10
bool GradientLayer::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358be0
bool GradientLayer::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b39cc
void GradientLayer::UpdateSize()
{
}

// 0x2b46d0
void GradientLayer::UpdateSpecific(long long)
{
}

// 0x40fb78
void GradientLayer::PaintSpecific(Renderer *renderer, const int &x, const int &y, const int &width, const int &height)
{
    renderer->PushColor();
    renderer->SetRasterFillMode(NamcoWorks::System::Rendering::RASTER_FILL_GRADIENT);
    renderer->SetRasterGradientRect(x, y, width, height);
    renderer->SetRasterGradientColors(m_TopLeft, m_TopRight, m_BottomRight, m_BottomLeft);
    renderer->FillRect(x, y, width, height);
    renderer->SetRasterFillMode(NamcoWorks::System::Rendering::RASTER_FILL_PLAIN);
    renderer->PopColor();
}
