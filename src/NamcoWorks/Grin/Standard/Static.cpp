// NamcoWorks::Grin::Standard::Static, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Standard/Static.h"
#include "NamcoWorks/Grin/Layers/TextLayer.h"
#include "NamcoWorks/System/Rendering/Renderer.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Rendering::Renderer;

ClassDesc *Static::CD;

// 0x3bb3fc
Static::Static(const char *name) : LayeredWidget(name)
{
    Init(true);
}

// 0x3bb8b0: named LayeredWidget
Static::Static(bool layers) : LayeredWidget("LayeredWidget")
{
    Init(layers);
}

// 0x3bb864
void *Static::InstantiateClass()
{
    return new Static("Static");
}

// 0x2b3514
ClassDesc *Static::GetCD()
{
    return CD;
}

// 0x362a8c
bool Static::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355ba0
bool Static::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b70e8
Static::~Static()
{
}

// 0x32e668
String Static::GetDescription()
{
    return Widget::GetDescription();
}

// 0x3bb28c: 100 by 40, black on transparent, with a sample caption; the caption becomes the description. With layers,
// one text layer for the caption.
void Static::Init(bool layers)
{
    m_Layout.right = 100;
    m_Layout.left = 0;
    m_Layout.bottom = 0x28;
    m_Layout.top = 0;
    m_bAutoSize = false;
    SetTxtColor(Color::BLACK);
    SetBkgColor(Color::TRANSPARENCY);
    SetCaption(StringUTF8("The quick brown fox jumps over the lazy dog"));
    m_nAngle = 0.0f;
    DoAddProperties();
    m_sCaption = GetDescription();
    InitDefaultStateLayers();
    if (layers) {
        CreateTextLayers("Static Caption", 0);
        int index = 0;
        Layers::TextLayer *text = (Layers::TextLayer *)GetLayer(index, 0);
        text->m_bIsDefaultTextLayer = true;
    }
}

// 0x39b228
void Static::DoAddProperties()
{
    LayeredWidget::DoAddProperties();
    AddCategory("Specific");
    AddProperty("Autosize", "m_bAutoSize", &m_bAutoSize);
    AddProperty("Angle", "m_nAngle", &m_nAngle);
}

// 0x393500: the caption's text layer takes the text colour and the whole widget
void Static::OnPaint(Renderer *renderer, Appearance *appearance)
{
    int index = 0;
    Layers::Layer *layer = GetLayer(index, 0);
    if (layer != nullptr && layer->IsKindOf(Layers::TextLayer::CD) &&
        ((Layers::TextLayer *)layer)->m_bIsDefaultTextLayer.m_iValue == 1) {
        Color colour(*GetTxtColor());
        layer->SetColor(colour);
        layer->SetLayout((System::Reflection::nwObject *)this);
    }
    LayeredWidget::OnPaint(renderer, appearance);
}

} } }
