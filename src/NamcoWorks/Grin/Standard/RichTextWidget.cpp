// NamcoWorks::Grin::Standard::RichTextWidget, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/Grin/Standard/HyperLink.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/DynamicLayout.h"
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/Modules/BrowserLaunch.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "Platform/Log.h"
#include "tinyxml.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace NamcoWorks { namespace Grin { namespace Standard {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;
using System::Events::EventDispatcher;
using System::Events::GenericEvent;
using System::Importers::Font;
using System::Importers::ImageData;
using System::Kernel::Root;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;
using System::Rendering::Renderer;
using System::Resources::ResourceItem;
using System::Resources::ResourceManager;
using System::Text::TextRenderer;

ClassDesc *RichTextWidget::CD;

// 0x3b2c14: not set by the game (whatever operator new left): the flags other than bit 0, the text properties'
// padding and the default font: 0 here, so the text before any <font> tag has no font of its own
RichTextWidget::RichTextWidget(const char *name) : Widget(name), m_Flags(0)
{
    memset(&m_CrtTextProps, 0, sizeof m_CrtTextProps);
    memset(&m_DefTextProps, 0, sizeof m_DefTextProps);
    *(Color *)m_CrtTextProps.m_Color = Color();
    *(Color *)m_DefTextProps.m_Color = Color();
    m_Flags &= 0xfe;
    SetBkgColor(Color::WHITE);
    SetTxtColor(Color::BLACK);
    Widget::DoAddProperties();
    m_sFontName = (char *)"";
    *(Color *)m_DefTextProps.m_Color = Color::WHITE;
    m_DefTextProps.m_fScaleX = 1.0f;
    m_DefTextProps.m_fScaleY = 1.0f;
    m_CrtTextProps.m_fScaleX = 1.0f;
    m_CrtTextProps.m_fScaleY = 1.0f;
    *(Color *)m_CrtTextProps.m_Color = *(Color *)m_DefTextProps.m_Color;
    m_CrtTextProps.m_pFont = m_DefTextProps.m_pFont;
    m_pCrtLink = nullptr;
    m_CrtRegion.m_pBlock = nullptr;
    m_CrtRegion.m_iFirst = 0;
    m_CrtRegion.m_iLast = 0;
    m_CrtRegion.m_Rect = nwRectT<int>();
    m_eHAlign = TextRenderer::TRHALLIGN_LEFT;
    m_eVAlign = TextRenderer::TRVALLIGN_TOP;
    m_CustomColor = Color(-1);
    m_bUseCustomColor = false;
    m_sCaption = GetDescription();
}

// 0x3b2f44
void *RichTextWidget::InstantiateClass()
{
    return new RichTextWidget("RichTextWidget");
}

// 0x2b3808
ClassDesc *RichTextWidget::GetCD()
{
    return CD;
}

// 0x362bf4
bool RichTextWidget::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355680
bool RichTextWidget::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b1458: the hyperlink children are left to the widget's own deletion of its children
RichTextWidget::~RichTextWidget()
{
    delRTInfo();
}

// 0x32e608
String RichTextWidget::GetDescription()
{
    return Widget::GetDescription();
}

// 0x38f060: Widget's
void RichTextWidget::OnPropertyChanged(nw_property *property)
{
    Widget::OnPropertyChanged(property);
}

// 0x3921f4: a selected event from one of the hyperlinks (any HyperLink) opens its address, once
int RichTextWidget::OnUpdate(long long ticks)
{
    GenericEvent *event = Root::Events()->GetFirstEvent(WidgetEvent::CD);
    while (event != nullptr) {
        if ((long long)event->m_pParam1 == WidgetEvent::EVENT_SELECTED) {
            HyperLink *link = (HyperLink *)event->m_pSender;
            if (link->IsKindOf(HyperLink::CD)) {
                if (Modules::BrowserLaunch::m_pKernelModuleInst != nullptr) {
                    Modules::BrowserLaunch::m_pKernelModuleInst->LaunchLink(link->m_szAddress);
                }
                event->SetStatusFlag(GenericEvent::STATUS_HANDLED, true);
                break;
            }
        }
        event = Root::Events()->GetNextEvent(event, WidgetEvent::CD);
    }
    return Widget::OnUpdate(ticks);
}

// 0x411e54: the background over the whole widget, then the regions
void RichTextWidget::OnPaint(Renderer *renderer, Appearance *appearance)
{
    renderer->PushColor();
    nwRectT<int> rect(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
    renderer->SetColor(*GetBkgColor());
    renderer->FillRect(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
    drawRectangleRegions();
    renderer->PopColor();
}

// 0x342888: the appearance's frame border, 6 pixels out, in the background colour
void RichTextWidget::OnPrePaint(Renderer *renderer, Appearance *appearance)
{
    renderer->PushColor();
    renderer->SetColor(*GetBkgColor());
    appearance->DrawFrameBorder(renderer, -6, -6, (m_Layout.right - m_Layout.left) + 6,
                                (m_Layout.bottom - m_Layout.top) + 6);
    renderer->PopColor();
}

// 0x3b38b0
void RichTextWidget::OnResize()
{
    rebuildRTDrawInfo();
}

// 0x2b6bd8: the widget's own font is not changed
void RichTextWidget::SetFont(Font *font)
{
}

// 0x3b3b10: the text is wrapped in <richtexthdr>...<richtexthdr/> (the closing tag is an empty element, so the
// document is never closed; TinyXML keeps what it read)
void RichTextWidget::BuildRTObject(const char *text)
{
    delRTInfo();
    size_t length = strlen(text);
    char *xml = (char *)malloc((length & 0xffffffff) + 0x1f);
    sprintf(xml, "<%s>%s<%s/>", "richtexthdr", text, "richtexthdr");
    TiXmlDocument document;
    document.Parse(xml, nullptr, TIXML_ENCODING_UTF8);
    buildRTObject(&document);
    recordRectangleAreaToRegions();
    rebuildRTDrawInfo();
    free(xml);
}

// 0x3b38b4
void RichTextWidget::SetHAllign(TextRenderer::_ETRHALLIGN align)
{
    m_eHAlign = align;
    rebuildRTDrawInfo();
}

// 0x3b3a5c
void RichTextWidget::SetVAllign(TextRenderer::_ETRVALLIGN align)
{
    m_eVAlign = align;
    rebuildRTDrawInfo();
}

// 0x2de620: nothing is rebuilt; the colour is used from the next paint
void RichTextWidget::SetUseCustomColor(bool use, Color color)
{
    m_bUseCustomColor = use;
    m_CustomColor = color;
}

// 0x2de614
TextRenderer::_tTextProps *RichTextWidget::GetCrtTextProperties()
{
    return &m_CrtTextProps;
}

// 0x36ec28: a text node, or an element and its children (between opening and closing it), or a document's children
void RichTextWidget::buildRTObject(TiXmlNode *node)
{
    TiXmlText *text = node->ToText();
    if (text != nullptr) {
        buildRTObjectText(text);
    }
    TiXmlElement *element = node->ToElement();
    if (element != nullptr) {
        buildRTObjectElement(element);
        for (TiXmlNode *child = element->FirstChild(); child != nullptr; child = child->NextSibling()) {
            buildRTObject(child);
        }
        closeRTObjectElement(element);
    }
    TiXmlDocument *document = node->ToDocument();
    if (document != nullptr) {
        for (TiXmlNode *child = document->FirstChild(); child != nullptr; child = child->NextSibling()) {
            buildRTObject(child);
        }
    }
}

// 0x349d40: a text block in the current text properties and link; "\n" (backslash, n) becomes a line break. The
// block's length is its last character's place.
void RichTextWidget::buildRTObjectText(TiXmlText *text)
{
    TextObject *object = (TextObject *)calloc(1, 0x40);
    String unused;
    char *converted = _buildTextObjFromTE(text->Value());
    StringUTF8 characters(converted);
    free(converted);
    object->m_Block.m_pData = malloc((size_t)((long long)characters.Length() * 4));
    memcpy(object->m_Block.m_pData, characters.GetBuffer(), (size_t)((long long)characters.Length() * 4));
    object->m_Block.m_nLength = characters.Length() - 1;
    _nwKrnOutPrintfI("\tText %s\n", text->Value());
    object->m_Block.m_Text.m_fScaleX = m_CrtTextProps.m_fScaleX;
    object->m_Block.m_Text.m_fScaleY = m_CrtTextProps.m_fScaleY;
    *(Color *)object->m_Block.m_Text.m_Color = *(Color *)m_CrtTextProps.m_Color;
    object->m_Block.m_Text.m_pFont = m_CrtTextProps.m_pFont;
    object->m_pLink = m_pCrtLink;
    TextRenderer::_EOBJTYPE *block = &object->m_Block;
    m_Blocks.Add(block);
}

// 0x36eb3c
void RichTextWidget::buildRTObjectElement(TiXmlElement *element)
{
    const char *name = element->Value();
    if (strcmp("font", name) == 0) {
        buildRTObjectElementFont(element);
        return;
    }
    if (strcmp("image", name) == 0) {
        buildRTObjectElementImg(element);
        return;
    }
    if (strcmp("fd", name) == 0) {
        m_CrtTextProps.m_fScaleX = m_DefTextProps.m_fScaleX;
        m_CrtTextProps.m_fScaleY = m_DefTextProps.m_fScaleY;
        *(Color *)m_CrtTextProps.m_Color = *(Color *)m_DefTextProps.m_Color;
        m_CrtTextProps.m_pFont = m_DefTextProps.m_pFont;
    } else if (strcmp("hyperlink", name) == 0) {
        buildRTObjectElementHyperlink(element);
        return;
    }
}

// 0x36e360: name (a font resource), zoom (both scales), color (hexadecimal ARGB, up to 16 characters); a tag that
// leaves no font goes back to the defaults. Closing the tag changes nothing.
void RichTextWidget::buildRTObjectElementFont(TiXmlElement *element)
{
    for (TiXmlAttribute *attribute = element->FirstAttribute(); attribute != nullptr; attribute = attribute->Next()) {
        const char *name = attribute->Name();
        if (strcmp(name, "name") == 0) {
            m_CrtTextProps.m_pFont = openFont(attribute->Value());
        } else if (strcmp(name, "zoom") == 0) {
            sscanf(attribute->Value(), "%f", &m_CrtTextProps.m_fScaleX);
            m_CrtTextProps.m_fScaleY = m_CrtTextProps.m_fScaleX;
        } else if (strcmp(name, "color") == 0) {
            unsigned char hex[16];
            strncpy((char *)hex, attribute->Value(), 0x10);
            for (unsigned char *c = hex; *c != 0; c++) {
                *c = (unsigned char)tolower(*c);
            }
            int argb = 0;   // the game's is not set when the value is not hexadecimal (whatever was on its stack): 0 here
            sscanf((char *)hex, "%x", &argb);
            *(Color *)m_CrtTextProps.m_Color = Color(argb);
        } else {
            _nwKrnOutPrintfI("\tAttr Node %s %s\n", name, attribute->Value());
        }
    }
    if (m_CrtTextProps.m_pFont == nullptr) {
        m_CrtTextProps.m_fScaleX = m_DefTextProps.m_fScaleX;
        m_CrtTextProps.m_fScaleY = m_DefTextProps.m_fScaleY;
        *(Color *)m_CrtTextProps.m_Color = *(Color *)m_DefTextProps.m_Color;
        m_CrtTextProps.m_pFont = m_DefTextProps.m_pFont;
    }
}

// 0x36e7f0: an image block (scale 1, 1), in the current link; name (an image resource, looked up twice),
// verticalAlign (top 0, bottom 1, center 2, baseline 3), zoomReference="font", scalex, scaley, wrapping="singleLine".
// An image that was not found is dropped.
void RichTextWidget::buildRTObjectElementImg(TiXmlElement *element)
{
    TiXmlAttribute *attribute = element->FirstAttribute();
    TextRenderer::_EOBJTYPE *block = (TextRenderer::_EOBJTYPE *)calloc(1, 0x38);
    block->m_eType = 1;
    block->m_Image.m_fScaleX = 1.0f;
    block->m_Image.m_fScaleY = 1.0f;
    for (; attribute != nullptr; attribute = attribute->Next()) {
        _nwKrnOutPrintfI("\tAttr Node %s %s\n", attribute->Name(), attribute->Value());
        const char *name = attribute->Name();
        ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
        if (strcmp(name, "name") == 0) {
            if (ResourceManager::m_pKernelModuleInst != nullptr) {
                System::IO::FileType_t type = (System::IO::FileType_t)1;
                System::IO::FileDescriptor file(attribute->Value(), type);
                resources->GetResource(file);
                ResourceItem *item = resources->GetResource(file);
                if (item != nullptr) {
                    block->m_pData = item->m_pData;
                }
            }
            continue;
        }
        const char *value = attribute->Value();
        if (strcmp(name, "verticalAlign") == 0) {
            int align;
            if (strcmp(value, "top") == 0) {
                align = 0;
            } else if (strcmp(value, "center") == 0) {
                align = 2;
            } else if (strcmp(value, "baseline") == 0) {
                align = 3;
            } else if (strcmp(value, "bottom") == 0) {
                align = 1;
            } else {
                _nwKrnOutPrintfI("\tAttr Node %s %s\n", name, value);
                continue;
            }
            block->m_iMinBase = align;
        } else if (strcmp(name, "zoomReference") == 0) {
            if (strcmp(value, "font") == 0) {
                block->m_Image.m_bFitLineHeight = 1;
            }
        } else if (strcmp(name, "scalex") == 0) {
            float scale;
            if (sscanf(value, "%f", &scale) == 1) {
                block->m_Image.m_fScaleX = scale;
            }
        } else if (strcmp(name, "scaley") == 0) {
            float scale;
            if (sscanf(value, "%f", &scale) == 1) {
                block->m_Image.m_fScaleY = scale;
            }
        } else if (strcmp(name, "wrapping") == 0) {
            if (strcmp(value, "singleLine") == 0) {
                block->m_bEndsLine = 1;
            }
        } else {
            _nwKrnOutPrintfI("\tAttr Node %s %s\n", name, value);
        }
    }
    block->m_Image.m_pLink = m_pCrtLink;
    if (block->m_pData == nullptr) {
        free(block);
        return;
    }
    m_Blocks.Add(block);
}

// 0x3122a0: each address attribute makes a new link (an earlier one of the same tag is not freed)
void RichTextWidget::buildRTObjectElementHyperlink(TiXmlElement *element)
{
    for (TiXmlAttribute *attribute = element->FirstAttribute(); attribute != nullptr; attribute = attribute->Next()) {
        if (strcmp(attribute->Name(), "address") == 0) {
            const char *address = attribute->Value();
            HyperlinkDescriptor *link = new HyperlinkDescriptor;
            link->m_szAddress = strdup(address);
            m_pCrtLink = link;
        }
    }
}

// 0x34a2d0: closing a hyperlink keeps its link (even none) and ends it
void RichTextWidget::closeRTObjectElement(TiXmlElement *element)
{
    if (strcmp("hyperlink", element->Value()) == 0) {
        m_Links.Add(m_pCrtLink);
        m_pCrtLink = nullptr;
    }
}

// 0x36e358
Font *RichTextWidget::openFont(const char *name)
{
    return Appearance::_GetFontByName(name);
}

// 0x34a208: the blocks (and a text block's characters) and the links are freed; the region being gathered is
// cleared, the regions and hyperlink children are not
void RichTextWidget::delRTInfo()
{
    for (int i = 0; i < m_Blocks.m_nCount; i++) {
        if (m_Blocks[i]->m_eType == 0) {
            free(m_Blocks[i]->m_pData);
        }
        free(m_Blocks[i]);
        m_Blocks[i] = nullptr;
    }
    m_Blocks.m_nCount = 0;
    for (int i = 0; i < m_Links.m_nCount; i++) {
        HyperlinkDescriptor *link = m_Links[i];
        if (link != nullptr) {
            free(link->m_szAddress);
            delete link;
            m_Links[i] = nullptr;
        }
    }
    m_Links.Clear();
    m_CrtRegion.m_pBlock = nullptr;
    m_CrtRegion.m_iFirst = 0;
    m_CrtRegion.m_iLast = 0;
    m_CrtRegion.m_Rect = nwRectT<int>();
}

// 0x378f0c: the regions, the region being gathered, the hyperlink children (deleted) and the bounds
void RichTextWidget::flushRenderingInfo()
{
    m_Regions.Clear();
    m_CrtRegion.m_pBlock = nullptr;
    m_CrtRegion.m_iFirst = 0;
    m_CrtRegion.m_iLast = 0;
    m_CrtRegion.m_Rect = nwRectT<int>();
    for (int i = 0; i < m_HyperLinks.m_nCount; i++) {
        HyperLink *link = m_HyperLinks[i];
        if (link != nullptr) {
            delete link;
        }
    }
    m_HyperLinks.Clear();
    m_Flags &= 0xfe;
    m_Bounds = nwRectT<int>(0, 0, 0, 0);
}

// 0x3b37a8: the blocks laid out in the widget (in its font, the letter spacing the font's) with the alignment
void RichTextWidget::rebuildRTDrawInfo()
{
    flushRenderingInfo();
    if (m_Blocks.m_nCount != 0 && m_Blocks.m_Items.data() != nullptr) {
        TextRenderer text(GetFont(), 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
        CDrawTextBlocksInWidget drawer;
        drawer.m_pWidget = this;
        nwRectT<int> rect(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
        TextRenderer::_EOBJTYPE **blocks = nullptr;
        if (m_Blocks.m_nCount != 0) {
            blocks = m_Blocks.m_Items.data();
        }
        text.DrawTextBlocks(blocks, m_Blocks.m_nCount, rect, &drawer, m_eHAlign, m_eVAlign);
        recordRectangleAreaToRegions();
    }
}

// 0x3b3740: the piece moved right by its x (its y is not used)
void RichTextWidget::CDrawTextBlocksInWidget::DrawRectangle(int index, int x, int y, nwRectT<int> *rect,
                                                            TextRenderer::_EOBJTYPE *block, float scaleX, float scaleY)
{
    nwRectT<int> moved;
    moved.Set(*rect);
    int dy = 0;
    moved.Offset(x, dy);
    m_pWidget->addRectangleToRegions(index, block, &moved);
}

// 0x2b3818
RichTextWidget::CDrawTextBlocksInWidget::~CDrawTextBlocksInWidget()
{
}

// 0x3b3678: a piece of the same block on the same line (same top and bottom) extends the run being gathered;
// any other piece ends it and starts a new one
void RichTextWidget::addRectangleToRegions(int index, TextRenderer::_EOBJTYPE *block, nwRectT<int> *rect)
{
    if ((m_Flags & 1) == 0) {
        m_Bounds = *rect;
        m_Flags |= 1;
    } else {
        m_Bounds.Combine(m_Bounds, *rect);
    }
    if (m_CrtRegion.m_pBlock == block && rect->top == m_CrtRegion.m_Rect.top &&
        rect->bottom == m_CrtRegion.m_Rect.bottom) {
        m_CrtRegion.m_iLast = index;
        m_CrtRegion.m_Rect.right = rect->right;
    } else {
        recordRectangleAreaToRegions();
        m_CrtRegion.m_iFirst = index;
        m_CrtRegion.m_iLast = index;
        m_CrtRegion.m_pBlock = block;
        m_CrtRegion.m_Rect = *rect;
    }
}

// 0x3b357c: the run being gathered becomes a region, or, for linked text, a hyperlink child (a linked image does
// nothing). The run is kept, so recording it again records it twice.
void RichTextWidget::recordRectangleAreaToRegions()
{
    TextRenderer::_EOBJTYPE *block = m_CrtRegion.m_pBlock;
    if (block == nullptr) {
        return;
    }
    if (block->m_eType == 1) {
        if (block->m_Image.m_pLink != nullptr) {
            recordHyperlinkImgW();
            return;
        }
    } else if (block->m_eType == 0 && ((TextObject *)block)->m_pLink != nullptr) {
        recordHyperlinkTextW();
        return;
    }
    m_Regions.Add(m_CrtRegion);
}

// 0x3b335c: a HyperLink child over the run, with the run's text (from the block's characters, its last one left
// out), colour, font and scale and the link's address; it is shown and not sized to its caption
void RichTextWidget::recordHyperlinkTextW()
{
    TextObject *object = (TextObject *)m_CrtRegion.m_pBlock;
    HyperLink *link = new HyperLink("HyperLink");
    link->SetParent(this);
    link->SetCaption(StringUTF8("HyperCapt"));
    link->SetPosition(m_CrtRegion.m_Rect.left, m_CrtRegion.m_Rect.top);
    link->SetSize(m_CrtRegion.m_Rect.right - m_CrtRegion.m_Rect.left, m_CrtRegion.m_Rect.bottom - m_CrtRegion.m_Rect.top);
    link->SetVisible(true);
    link->m_Color = Color(*(Color *)object->m_Block.m_Text.m_Color);
    link->SetFont(object->m_Block.m_Text.m_pFont);
    link->m_fScaleX = object->m_Block.m_Text.m_fScaleX;
    link->m_fScaleY = object->m_Block.m_Text.m_fScaleY;
    link->m_bAutoSize = false;
    StringUTF8 caption((const int *)object->m_Block.m_pData, object->m_Block.m_nLength);
    caption = caption.Substring((unsigned int)(m_CrtRegion.m_iFirst - (int)object->m_Block.m_nFirst),
                                (unsigned int)(m_CrtRegion.m_iLast - (int)object->m_Block.m_nFirst));
    link->SetCaption(caption);
    link->m_szAddress = object->m_pLink->m_szAddress;
    m_HyperLinks.Add(link);
}

// 0x2de61c: linked images make nothing
void RichTextWidget::recordHyperlinkImgW()
{
}

// 0x408acc: images at their region's size (the whole texture), text from the run's first character, each block's
// text in its own font, scale and colour (or the custom colour)
void RichTextWidget::drawRectangleRegions()
{
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    if (Renderer::m_pKernelModuleInst == nullptr) {
        return;
    }
    for (int i = 0; i < m_Regions.m_nCount; i++) {
        _tDrawRegion &region = m_Regions[i];
        TextRenderer::_EOBJTYPE *block = region.m_pBlock;
        if (block->m_eType == 1) {
            int unit = 0;
            ImageData *image = (ImageData *)block->m_pData;
            renderer->SetTexture(unit, image);
            renderer->SetColor(Color::WHITE);
            int left = region.m_Rect.left;
            int top = region.m_Rect.top;
            int right = region.m_Rect.right;
            int bottom = region.m_Rect.bottom;
            int width = image->m_iWidth.operator int();
            int height = image->m_iHeight.operator int();
            renderer->DrawTexi(left, top, right - left, bottom - top, 0, 0, width, height, 0, 0);
        } else {
            TextRenderer text(block->m_Text.m_pFont, -1, block->m_Text.m_fScaleX, block->m_Text.m_fScaleY, 1.0f, 1.0f);
            int place = region.m_iFirst - (int)block->m_nFirst;
            if (m_bUseCustomColor) {
                text.m_Color = m_CustomColor;
            } else {
                text.m_Color = *(Color *)block->m_Text.m_Color;
            }
            text.DrawStringLite((unsigned int *)block->m_pData + place, (region.m_iLast - region.m_iFirst) + 1,
                                region.m_Rect.left, region.m_Rect.top, 0, 0x10001);
        }
    }
}

// 0x2de554: a copy with each backslash followed by n made a line break
char *RichTextWidget::_buildTextObjFromTE(const char *text)
{
    unsigned int count = 0;
    unsigned int size = (unsigned int)strlen(text) + 1;
    unsigned int i = 0;
    char *buffer = (char *)malloc(size);
    while (text[i] != '\0') {
        char c = text[i];
        unsigned int next = i + 1;
        if (c == '\\' && text[next] == 'n') {
            next = i + 2;
            _addchar(&buffer, &size, &count, '\n');
        } else {
            _addchar(&buffer, &size, &count, c);
        }
        i = next;
    }
    _addchar(&buffer, &size, &count, '\0');
    return buffer;
}

// 0x2de4e8: grown by 10 when full
void RichTextWidget::_addchar(char **buffer, unsigned int *size, unsigned int *count, char c)
{
    if (*size <= *count) {
        *size = *size + 10;
        *buffer = (char *)realloc(*buffer, *size);
    }
    (*buffer)[*count] = c;
    *count = *count + 1;
}

// 0x3153f4: debugging (not called by the game): the text's XML tree printed; white space is kept from now on in
// every TinyXML parse
void RichTextWidget::_dbgOutputXMLText(const char *text)
{
    TiXmlDocument document;
    TiXmlBase::SetCondenseWhiteSpace(false);
    document.Parse(text, nullptr, TIXML_ENCODING_UTF8);
    _dbgOutputXMLTextNode(&document, 0);
}

// 0x311f64: debugging: a node, its element's text and name and the children
void RichTextWidget::_dbgOutputXMLTextNode(TiXmlNode *node, int depth)
{
    TiXmlText *text = node->ToText();
    if (text != nullptr) {
        _nwKrnOutPrintfI("TiText: %s ", text->Value());
    }
    TiXmlElement *element = node->ToElement();
    if (element == nullptr) {
        _nwKrnOutPrintfI("\n");
    } else {
        _nwKrnOutPrintfI("%s %s\n", element->GetText(), element->Value());
        for (TiXmlNode *child = element->FirstChild(); child != nullptr; child = child->NextSibling()) {
            _dbgOutputXMLTextNode(child, depth + 1);
        }
    }
    TiXmlDocument *document = node->ToDocument();
    if (document != nullptr) {
        _nwKrnOutPrintfI("Doc: %s\n", document->Value());
        for (TiXmlNode *child = document->FirstChild(); child != nullptr; child = child->NextSibling()) {
            _dbgOutputXMLTextNode(child, depth + 1);
        }
    }
}

// 0x2de4e4: debugging: nothing
void RichTextWidget::_dbgOutputXMLTextInfo(TiXmlNode *node, int depth)
{
}

} } }
