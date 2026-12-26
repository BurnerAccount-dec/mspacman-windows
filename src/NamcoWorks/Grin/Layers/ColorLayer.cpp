// NamcoWorks::Grin::Layers::ColorLayer, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Layers/ColorLayer.h"
#include "NamcoWorks/System/Rendering/Renderer.h"

namespace NamcoWorks { namespace Grin { namespace Layers {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Rendering::Renderer;

ClassDesc *ColorLayer::CD;

// 0x3950c8
ColorLayer::ColorLayer()
{
}

// 0x395138
ColorLayer::ColorLayer(Color color)
{
    m_color = Color(color);
}

// 0x3950f4
void *ColorLayer::InstantiateClass()
{
    return new ColorLayer();
}

// 0x2b3488
ClassDesc *ColorLayer::GetCD()
{
    return CD;
}

// 0x363124
bool ColorLayer::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358b98
bool ColorLayer::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x380838
ColorLayer::~ColorLayer()
{
}

// 0x3293f0
String ColorLayer::GetDescription()
{
    return String("ColorLayer");
}

// 0x2b3498
void ColorLayer::UpdateSize()
{
}

// 0x2b6ac8
void ColorLayer::UpdateSpecific(long long)
{
}

// 0x411134
void ColorLayer::PaintSpecific(Renderer *renderer, const int &x, const int &y, const int &width, const int &height)
{
    renderer->FillRect(x, y, width, height);
}

} } }
