// NamcoWorks::Grin::Layers::TextLayer, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Layers/TextLayer.h"
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Text/TextRenderer.h"

namespace NamcoWorks { namespace Grin { namespace Layers {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;
using System::Importers::Font;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;
using System::Rendering::Renderer;
using System::Resources::ResourceItem;
using System::Resources::ResourceManager;
using System::Text::TextRenderer;

ClassDesc *TextLayer::CD;

// 0x39a95c: from a text renderer, its font, height, letter spacing and colour. Setting the colour fits the size before
// the request to is set; with no font yet that does nothing, so the request starts unset here.
TextLayer::TextLayer(TextRenderer *renderer) : m_pFont(nullptr), m_bToDoUpdateSize(false)
{
    m_eFitMode.SetItemNames("None;Auto-fit on X;Auto-fit on Y;Crop layout to text");
    int v0 = 0, v1 = 1, v2 = 2, v3 = 3;
    m_eFitMode.SetItemValues(v0, v1, v2, v3);
    m_eFitMode.m_iValue = 0;
    m_eTextHAlign.SetItemNames("Left;Right;Center");
    m_eTextHAlign.SetItemValues(v0, v1, v2);
    m_eTextHAlign.m_iValue = 0;
    m_eTextVAlign.SetItemNames("Top;Bottom;Center");
    m_eTextVAlign.SetItemValues(v0, v1, v2);
    m_eTextVAlign.m_iValue = 0;
    m_pFont = nullptr;
    m_iFontSize = -1;
    m_iFontSpaceSpacing = 0;
    m_iFontLetterSpacing = 0;
    m_color = Color(Color::BLACK);
    m_bToDoUpdateSize = true;
    TextLayer::DoAddProperties();
    if (renderer != nullptr) {
        m_pFont = renderer->m_pFont;
        m_iFontSize = renderer->GetFontHeight();
        m_iFontLetterSpacing = renderer->GetLetterSpacing();
        m_color = Color(renderer->m_Color);
    }
}

// 0x39adf0
void *TextLayer::InstantiateClass()
{
    return new TextLayer(nullptr);
}

// 0x2b3444
ClassDesc *TextLayer::GetCD()
{
    return CD;
}

// 0x362fbc
bool TextLayer::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358a30
bool TextLayer::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x380db8
TextLayer::~TextLayer()
{
}

// 0x328198
String TextLayer::GetDescription()
{
    const char *text;
    if (m_sCaption.m_sValue.Length() == 0) {
        text = "Grin Text Layer";
    } else {
        text = m_sCaption.m_sValue.c_str();
    }
    return String(text);
}

// 0x390f00: a new font is loaded; a new font or text fits the size again
void TextLayer::OnPropertyChanged(nw_property *property)
{
    Layer::OnPropertyChanged(property);
    if (property == &m_sFontName) {
        UpdateFont(property);
    } else if (property != &m_sCaption) {
        UpdateSize();
        return;
    }
    m_bToDoUpdateSize = true;
    UpdateSize();
}

// 0x39a808
void TextLayer::DoAddProperties()
{
    Layer::DoAddProperties();
    AddCategory("Appearance");
    AddProperty("Text", "m_sCaption", &m_sCaption);
    AddCategory("Font");
    AddProperty("Font name", "m_sFontName", &m_sFontName);
    AddProperty("Font height", "m_iFontSize", &m_iFontSize);
    AddProperty("Letter spacing", "m_iFontLetterSpacing", &m_iFontLetterSpacing);
    AddProperty("Space width", "m_iFontSpaceSpacing", &m_iFontSpaceSpacing);
    AddCategory("Flags");
    AddProperty("Default caption", "m_bIsDefaultTextLayer", &m_bIsDefaultTextLayer);
    AddCategory("Layout");
    AddProperty("Layout Fit Mode", "m_eFitMode", &m_eFitMode);
    AddProperty("Text Justify", "m_eTextHAlign", &m_eTextHAlign);
    AddProperty("Text Vertical Allign", "m_eTextVAlign", &m_eTextVAlign);
}

// 0x3908fc: when asked to, fits the width (Auto-fit on X) or the height (Auto-fit on Y) to the text; with no text the
// request stays for later. The text is measured with the space width as the horizontal scale.
void TextLayer::UpdateSize()
{
    if (!m_bToDoUpdateSize) {
        return;
    }
    Font *font = GetFont();
    if (font == nullptr) {
        return;
    }
    nwObject *owner = GetOwner();
    StringUTF8 text(m_sCaption.m_sValue);
    if (m_bIsDefaultTextLayer.m_iValue == 1) {
        text = ((GrinItem *)owner)->GetCaption();
    }
    if (text.Length() < 1) {
        return;
    }
    TextRenderer renderer(font, (int)m_iFontLetterSpacing, (float)(int)m_iFontSpaceSpacing, 1.0f, 1.0f, 1.0f);
    if ((int)m_eFitMode == 0 || (int)m_eFitMode == 3) {
        renderer.ModifyStringToFit((char *)text.c_str(), GetWidth());
    }
    nwRectT<int> box;
    nwRectT<int> metrics;
    switch ((int)m_eFitMode) {
    case 0: {
        nwRectT<int> layout = GetLayout();
        box = layout;
        break;
    }
    case 1: {
        int x = GetPosX();
        int y = GetPosY();
        int width = 0x7fffffff;
        int height = GetHeight();
        nwRectT<int> rect(x, y, width, height);
        box = rect;
        break;
    }
    case 2: {
        int x = GetPosX();
        int y = GetPosY();
        int width = GetWidth();
        int height = 0x7fffffff;
        nwRectT<int> rect(x, y, width, height);
        box = rect;
        break;
    }
    case 3:
        renderer.GetMetrics(text.c_str(), &box, 0);
        break;
    }
    if ((int)m_eFitMode == 0 || (int)m_eFitMode == 3) {
        metrics = box;
    } else {
        renderer.GetRestrictedMetrics(text.c_str(), &box, &metrics, 1);
    }
    if ((int)m_eFitMode == 1) {
        SetSize(metrics.right - metrics.left, GetHeight());
    } else if ((int)m_eFitMode == 2) {
        int width = GetWidth();
        SetSize(width, metrics.bottom - metrics.top);
    }
    m_bToDoUpdateSize = false;
}

// 0x2b6af4
void TextLayer::UpdateSpecific(long long)
{
}

// 0x37d530: in the renderer's colour, clipped to the layer; with no font nothing is drawn. The text is written with
// the space width as the letter spacing and the letter spacing as the horizontal scale.
void TextLayer::PaintSpecific(Renderer *renderer, const int &x, const int &y, const int &width, const int &height)
{
    Font *font = GetFont();
    if (font == nullptr) {
        return;
    }
    TextRenderer text(font, (int)m_iFontSpaceSpacing, (float)(int)m_iFontLetterSpacing, 1.0f, 1.0f, 1.0f);
    text.SetFontHeight(GetFontSize());
    text.m_Color = Color(renderer->m_Color);
    renderer->PushClipState();
    renderer->SetClip(x, y, width, height, false);
    nwObject *owner = GetOwner();
    if (owner != nullptr) {
        StringUTF8 caption(m_sCaption.m_sValue);
        if (m_bIsDefaultTextLayer.m_iValue == 1) {
            caption = ((GrinItem *)owner)->GetCaption();
        }
        if (0 < caption.Length()) {
            if (m_bToDoUpdateSize) {
                UpdateSize();
            }
            unsigned int hAlign;
            if ((int)m_eTextHAlign == 0) {
                hAlign = 1;
            } else {
                hAlign = 4;
                if ((int)m_eTextHAlign != 1) {
                    hAlign = 2;
                }
            }
            unsigned int vAlign;
            if ((int)m_eTextVAlign == 0) {
                vAlign = 0x10000;
            } else {
                vAlign = 0x40000;
                if ((int)m_eTextVAlign != 1) {
                    vAlign = 0x20000;
                }
            }
            nwRectT<int> rect(x, y, width, height);
            text.m_Color = Color(renderer->m_Color);
            text.DrawString(&caption, rect, vAlign | hAlign, nullptr);
        }
    }
    renderer->PopClipState();
}

// 0x2526c4
Font *TextLayer::GetFont()
{
    if (m_pFont == nullptr && (Widget *)m_pOwner != nullptr) {
        return ((Widget *)m_pOwner)->GetFont();
    }
    return m_pFont;
}

// 0x2526e0: the widget's font height when the layer has no font of its own
int TextLayer::GetFontSize()
{
    Widget *owner;
    if (m_pFont == nullptr && (owner = (Widget *)m_pOwner) != nullptr && owner->GetFont() != nullptr) {
        return owner->GetFont()->GetFontHeight();
    }
    return (int)m_iFontSize;
}

// 0x36e528: loads the font named by the layer; the letter and space widths and (when not set) the height come from
// it, the height scaled by the device's font scaling. A name that is not a font is cleared.
void TextLayer::UpdateFont(nw_property *)
{
    TextLayer *layer = this;
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (ResourceManager::m_pKernelModuleInst == nullptr) {
        return;
    }
    System::IO::FileType_t type = (System::IO::FileType_t)4;
    System::IO::FileDescriptor file(layer->m_sFontName.m_sValue, type);
    ResourceItem *item = resources->GetResource(file);
    if (item == nullptr || !item->m_pData->IsKindOf(Font::CD)) {
        layer->m_pFont = nullptr;
        layer->m_sFontName.m_sValue = "";
    } else {
        layer->m_pFont = (Font *)item->m_pData;
    }
    if (layer->m_pFont == nullptr) {
        layer->m_iFontLetterSpacing.m_iValue = 0;
    } else {
        layer->m_iFontLetterSpacing.m_iValue = layer->m_pFont->GetLetterSpacing();
        layer->m_iFontSpaceSpacing.m_iValue = layer->m_pFont->GetSpaceSize();
        if (layer->m_iFontSize.m_iValue < 1) {
            int height = layer->m_pFont->GetFontHeight();
            layer->m_iFontSize.m_iValue = (height * System::Configuration::DeviceProfile::m_nFontScaling) / 100;
        }
    }
}

} } }
