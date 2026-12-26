// NamcoWorks::Grin::Appearance, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/Layers/NineGridLayer.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Text/TextRenderer.h"
#include <climits>
#include <cmath>
#include <cstring>

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using Layers::NineGridLayer;
using System::Importers::Font;
using System::Importers::ImageData;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nwObject;
using System::Rendering::Renderer;
using System::Resources::ResourceItem;
using System::Resources::ResourceManager;
using System::Text::TextRenderer;

System::Reflection::ClassDesc *Appearance::CD;

// fcvtzs: saturating, NaN to 0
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

// 0x35dfc0
Appearance::Appearance()
{
    m_pCreator = nullptr;
    Init();
    InitFonts();
}

// 0x35e0dc
Appearance::Appearance(nwObject *creator)
{
    m_pCreator = (Widget *)creator;
    Init();
    InitFonts();
}

// 0x35e098
void *Appearance::InstantiateClass()
{
    return new Appearance();
}

// 0x2b33a4
ClassDesc *Appearance::GetCD()
{
    return CD;
}

// 0x363444
bool Appearance::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358cb8
bool Appearance::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35e1b8
Appearance::~Appearance()
{
    DeleteFonts();
    DeleteInternalLayers();
}

// 0x327da8
String Appearance::GetDescription()
{
    return String("GRIN Appearance");
}

// 0x2dadf4: no layers yet, and the default colours
void Appearance::Init()
{
    m_pGenericBackground = nullptr;
    m_pPointerArrow = nullptr;
    m_pResizeIcon = nullptr;
    m_pMoveIcon = nullptr;
    m_pCtxMenuIcon = nullptr;
    m_pHidden = nullptr;
    m_pLock = nullptr;
    m_pPlusIcon = nullptr;
    m_pMinusIcon = nullptr;
    m_pTransparency = nullptr;
    m_pDesktopBackground = nullptr;
    m_pWindowGlow = nullptr;
    m_pWidgetGlow = nullptr;
    m_pFrameBorder = nullptr;
    m_pFrameBackground = nullptr;
    m_pWindowBackground = nullptr;
    m_pMenuArrow = nullptr;
    m_pWidgetBackground = nullptr;
    m_pRoundDot = nullptr;
    m_pRoundDotOn = nullptr;
    m_pGrinLoading = nullptr;
    m_pGrinLoading2 = nullptr;
    unsigned char rgb[3] = {0xff, 0xff, 0xff};
    m_cListBkgColor = Color(rgb[0], rgb[1], rgb[2]);
    rgb[2] = 0xff; rgb[0] = 0xe7; rgb[1] = 0xef;
    m_cListAlternateBkgColor = Color(rgb[0], rgb[1], rgb[2]);
    rgb[0] = 0xe6; rgb[1] = 0xe6; rgb[2] = 0xe6;
    m_cListSeparatorColor = Color(rgb[0], rgb[1], rgb[2]);
    rgb[0] = 0xf0; rgb[1] = 0xf0; rgb[2] = 0xf0;
    m_cSelectionTxtColor = Color(rgb[0], rgb[1], rgb[2]);
    rgb[0] = 0x11; rgb[1] = 0x89; rgb[2] = 0xdd;
    m_cSelectionBkgColor = Color(rgb[0], rgb[1], rgb[2]);
    rgb[2] = 0xff; rgb[0] = 0x65; rgb[1] = 0xbf;
    m_cSelectionLightColor = Color(rgb[0], rgb[1], rgb[2]);
    rgb[0] = 0xd2; rgb[1] = 0xd2; rgb[2] = 0xd2;
    m_cDisabledColor = Color(rgb[0], rgb[1], rgb[2]);
    m_cStandardBkgColor = Color::WHITE;
    rgb[0] = 0x40; rgb[1] = 0x40; rgb[2] = 0x40;
    m_cStandardTxtColor = Color(rgb[0], rgb[1], rgb[2]);
}

// 0x33c6a0: 14 fonts, none loaded
void Appearance::InitFonts()
{
    m_Fonts.Resize(14);
    for (int i = 0; i < 14; i++) {
        m_Fonts[i] = nullptr;
    }
}

// 0x2db02c: the fonts are resources, not the appearance's
void Appearance::DeleteFonts()
{
}

// 0x399cc8: the parts cut from the skin image (the transparency checkerboard comes from "default.png"). The widget
// background's top and bottom borders are not set to repeat: the window background's are set a second time instead.
void Appearance::InitLayers(String image)
{
    DeleteInternalLayers();
    const char *name = image.c_str();
    m_pGenericBackground = new NineGridLayer();
    m_pGenericBackground->SetImageName(name);
    m_pGenericBackground->SetTextureCoordinates(0x57, 299, 0x1b, 0x1b);
    m_pGenericBackground->SetOffsets(8, 8, 8, 8);
    m_pGenericBackground->SetColor(Color(Color::WHITE));
    m_pPointerArrow = new NineGridLayer();
    m_pPointerArrow->SetImageName(name);
    m_pPointerArrow->SetTextureCoordinates(0x5d, 0xf8, 0x1b, 0x1b);
    m_pResizeIcon = new NineGridLayer();
    m_pResizeIcon->SetImageName(name);
    m_pResizeIcon->SetTextureCoordinates(0xfb, 5, 0x12, 0x12);
    m_pMoveIcon = new NineGridLayer();
    m_pMoveIcon->SetImageName(name);
    m_pMoveIcon->SetTextureCoordinates(0x5a, 0x192, 0x1a, 0x1b);
    m_pCtxMenuIcon = new NineGridLayer();
    m_pCtxMenuIcon->SetImageName(name);
    m_pCtxMenuIcon->SetTextureCoordinates(0x3d, 0x17c, 0x17, 0x17);
    m_pLock = new NineGridLayer();
    m_pLock->SetImageName(name);
    m_pLock->SetTextureCoordinates(0x193, 0x80, 0x10, 0x10);
    m_pHidden = new NineGridLayer();
    m_pHidden->SetImageName(name);
    m_pHidden->SetTextureCoordinates(0x192, 0xb4, 0x10, 0x10);
    m_pTransparency = NineGridLayer::CreateLayerFromImage("default.png");
    m_pDesktopBackground = NineGridLayer::CreateLayerFromImage(image);
    m_pDesktopBackground->SetTextureCoordinates(0x1b0, 0x7d, 0x3a, 0x3a);
    m_pWindowGlow = NineGridLayer::CreateLayerFromImage(image);
    m_pWindowGlow->SetTextureCoordinates(0x84, 0x13b, 0x10e, 0xc2);
    m_pWindowGlow->SetOffsets(0x20, 0x20, 0x20, 0x20);
    m_pWidgetGlow = NineGridLayer::CreateLayerFromImage(image);
    m_pWidgetGlow->SetTextureCoordinates(8, 0x34, 0x68, 0x24);
    m_pWidgetGlow->SetOffsets(0x10, 0x10, 0x10, 0x10);
    m_pWindowBackground = NineGridLayer::CreateLayerFromImage(image);
    m_pWindowBackground->SetTextureCoordinates(0x93, 0x83, 0xef, 0xa8);
    m_pWindowBackground->SetOffsets(10, 10, 10, 10);
    m_pWindowBackground->SetBackgroundRepeated(true);
    m_pWindowBackground->SetBorderTopBottomRepeated(true);
    m_pWindowBackground->SetBorderLeftRightRepeated(true);
    m_pWidgetBackground = NineGridLayer::CreateLayerFromImage(image);
    m_pWidgetBackground->SetTextureCoordinates(0xb, 0xc, 0x5f, 0x1e);
    m_pWidgetBackground->SetOffsets(0xc, 0xc, 0xb, 0xb);
    m_pWindowBackground->SetBorderTopBottomRepeated(true);
    m_pFrameBorder = NineGridLayer::CreateLayerFromImage(image);
    m_pFrameBorder->SetTextureCoordinates(0x1ab, 0xcf, 0x44, 0x85);
    m_pFrameBorder->SetOffsets(10, 10, 10, 10);
    m_pFrameBackground = NineGridLayer::CreateLayerFromImage(image);
    m_pFrameBackground->SetTextureCoordinates(0x1c8, 0x10d, 10, 10);
    m_pMenuArrow = NineGridLayer::CreateLayerFromImage(image);
    m_pMenuArrow->SetTextureCoordinates(0x6f, 0x6d, 10, 6);
    m_pRoundDot = NineGridLayer::CreateLayerFromImage(image);
    m_pRoundDot->SetTextureCoordinates(0x196, 0x69, 8, 8);
    m_pGrinLoading = NineGridLayer::CreateLayerFromImage(image);
    m_pGrinLoading->SetTextureCoordinates(0x2f, 0x1b0, 0x3e, 0x3e);
    m_pGrinLoading2 = NineGridLayer::CreateLayerFromImage(image);
    m_pGrinLoading2->SetTextureCoordinates(0x2f, 0x1b0, 0x3e, 0x3e);
}

// 0x2db030
void Appearance::DeleteInternalLayers()
{
    NineGridLayer **layers[] = {&m_pGenericBackground, &m_pPointerArrow, &m_pResizeIcon, &m_pMoveIcon, &m_pCtxMenuIcon, &m_pHidden,
                                &m_pLock, &m_pPlusIcon, &m_pMinusIcon, &m_pTransparency, &m_pDesktopBackground, &m_pWindowGlow,
                                &m_pWidgetGlow, &m_pFrameBorder, &m_pFrameBackground, &m_pWindowBackground, &m_pWidgetBackground,
                                &m_pMenuArrow, &m_pRoundDot, &m_pRoundDotOn, &m_pGrinLoading, &m_pGrinLoading2};
    for (NineGridLayer **layer : layers) {
        if (*layer != nullptr) {
            delete *layer;
            *layer = nullptr;
        }
    }
}

// 0x36e1b4: the font slot is cleared, then set when the resource loads (an index past the 14 is not refused)
void Appearance::InitFont(int index, const char *name, System::IO::FileType_t type)
{
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (ResourceManager::m_pKernelModuleInst != nullptr) {
        System::IO::FileDescriptor file(name, type);
        ResourceItem *item = resources->GetResource(file);
        m_Fonts[index] = nullptr;
        if (item != nullptr) {
            m_Fonts[index] = (Font *)item->m_pData;
        }
    }
}

// 0x2b626c: the font at the index, else the first one
Font *Appearance::GetFont(int index)
{
    Font *font = m_Fonts[index];
    if (font == nullptr) {
        font = m_Fonts[0];
    }
    return font;
}

// 0x36e27c: a font resource by name (a bitmap font for a name ending in "fnt")
Font *Appearance::_GetFontByName(const char *name)
{
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    Font *font = nullptr;
    if (ResourceManager::m_pKernelModuleInst != nullptr) {
        System::IO::FileType_t type = (System::IO::FileType_t)0xc;
        size_t length = strlen(name);
        if (strcmp(name + ((int)length - 3), "fnt") == 0) {
            type = (System::IO::FileType_t)0x10;
        }
        System::IO::FileDescriptor file(name, type);
        ResourceItem *item = resources->GetResource(file);
        font = nullptr;
        if (item != nullptr) {
            font = (Font *)item->m_pData;
        }
    }
    return font;
}

// 0x2b6280
void Appearance::DrawWindowBorder(Renderer *, int, int, int, int, StyleFlags_t)
{
}

// 0x392900: the rectangle is given by its corners
void Appearance::DrawWindowBackground(Renderer *r, int x, int y, int w, int h, StyleFlags_t)
{
    if (m_pWindowBackground != nullptr) {
        m_pWindowBackground->SetLayout(x, y, w - x, h - y);
        m_pWindowBackground->Paint(r);
    }
}

// 0x2b6284
void Appearance::DrawWindowTitleBar(Renderer *, int, int, int, int, StyleFlags_t)
{
}

// 0x2b628c
void Appearance::DrawWidgetBorder(Renderer *, int, int, int, int, StyleFlags_t)
{
}

// 0x39295c: the rectangle is given by its corners
void Appearance::DrawWidgetBackground(Renderer *r, int x, int y, int w, int h, StyleFlags_t)
{
    if (m_pWidgetBackground != nullptr) {
        m_pWidgetBackground->SetLayout(x, y, w - x, h - y);
        m_pWidgetBackground->Paint(r);
    }
}

// 0x2b6290
void Appearance::DrawSeparatorHorizontal(Renderer *, int, int, int, StyleFlags_t)
{
}

// 0x2b6294
void Appearance::DrawSeparatorVertical(Renderer *, int, int, int, StyleFlags_t)
{
}

// 0x2b6298
void Appearance::DrawScrollBarHorizontal(Renderer *, int, int, int, int, int, int, StyleFlags_t)
{
}

// 0x40fd70: a faint rounded track down to the bottom given, then the bar (at least an eighth of its size), shortened
// by twice what lies outside the track
void Appearance::DrawScrollBarVertical(Renderer *r, int x, int y, int h, int position, int size, StyleFlags_t)
{
    r->PushColor();
    Color color(r->m_Color);
    Color faint(color);
    faint.a = faint.a / 6;
    r->SetColor(faint);
    int bar = GetScrollBarSize();
    DrawRoundedScrollBar(r, x, y, bar, h);
    r->SetColor(color);
    int minimum = size / 8;
    int length = size;
    int top = position;
    if (position < y) {
        length = size - ToInt((float)(y - position) + (float)(y - position));
        top = y;
        if (length < minimum) {
            length = minimum;
        }
    }
    if (h < position + size) {
        float outside = (float)((position + size) - h);
        length = length - ToInt(outside + outside);
        if (length < minimum) {
            length = minimum;
        }
        top = h - length;
    }
    DrawRoundedScrollBar(r, x, top, bar, length);
    r->PopColor();
}

// 0x40fca8: a bar with ends rounded a line at a time
void Appearance::DrawRoundedScrollBar(Renderer *r, int x, int y, int w, int h)
{
    int radius = (w - w / 2) / 2;
    int top = y + radius;
    int length = h + radius * -2;
    r->FillRect(x, top, w, length);
    int i = x;
    for (;;) {
        int bottom = ((top + length) - x) + i;
        if (!(i - x < radius)) {
            break;
        }
        i = i + 1;
        w = w + -2;
        r->FillRect(i, (top + x) - i, w, 1);
        r->FillRect(i, bottom, w, 1);
    }
}

// 0x392a14: the rectangle is given by its corners
void Appearance::DrawWidgetGlow(Renderer *r, int x, int y, int w, int h, StyleFlags_t)
{
    if (m_pWidgetGlow != nullptr) {
        m_pWidgetGlow->SetLayout(x, y, w - x, h - y);
        m_pWidgetGlow->Paint(r);
    }
}

// 0x3929b8: the rectangle is given by its corners
void Appearance::DrawWindowGlow(Renderer *r, int x, int y, int w, int h, StyleFlags_t)
{
    if (m_pWindowGlow != nullptr) {
        m_pWindowGlow->SetLayout(x, y, w - x, h - y);
        m_pWindowGlow->Paint(r);
    }
}

// 0x392a70: the dot given (or the appearance's) when off, the ring given (or the appearance's, which is never made)
// when on
void Appearance::DrawRoundDot(Renderer *r, int x, int y, int w, int h, StyleFlags_t, bool on, NineGridLayer *dot,
                              NineGridLayer *ring)
{
    NineGridLayer *layer;
    if (!on) {
        layer = dot;
        if (layer == nullptr && (layer = m_pRoundDot) == nullptr) {
            return;
        }
    } else {
        layer = ring;
        if (layer == nullptr && (layer = m_pRoundDotOn) == nullptr) {
            return;
        }
    }
    layer->SetLayout(x, y, w - x, h - y);
    layer->Paint(r);
}

// 0x2b629c
void Appearance::DrawMenuBorder(Renderer *, int, int, int, int, StyleFlags_t)
{
}

// 0x2b62a0
void Appearance::DrawMenuBackground(Renderer *, int, int, int, int, StyleFlags_t)
{
}

// 0x2b62a4
void Appearance::DrawMenuItem(Renderer *, int, int, int, int, StyleFlags_t)
{
}

// 0x2b62a8
void Appearance::DrawCheckBoxBackground(Renderer *, int, int, int, int, StyleFlags_t)
{
}

// 0x2b62ac
void Appearance::DrawCheckBox(Renderer *, int, int, StyleFlags_t)
{
}

// 0x2b62b0
void Appearance::DrawCheckBoxCheck(Renderer *, int, int, StyleFlags_t)
{
}

// 0x2b62b4
void Appearance::DrawRadioBackground(Renderer *, int, int, int, int, StyleFlags_t)
{
}

// 0x2b62b8
void Appearance::DrawRadioCircle(Renderer *, int, int, int, StyleFlags_t)
{
}

// 0x2b62bc
void Appearance::DrawRadioDot(Renderer *, int, int, int, StyleFlags_t)
{
}

// 0x2b62c0
void Appearance::DrawComboBoxBackground(Renderer *, int, int, int, int, StyleFlags_t)
{
}

// 0x2b62c4
void Appearance::DrawSliderLineHorizontal(Renderer *, int, int, int, StyleFlags_t)
{
}

// 0x2b62c8
void Appearance::DrawSliderLineVertical(Renderer *, int, int, int, StyleFlags_t)
{
}

// 0x2b62cc
void Appearance::DrawSliderDot(Renderer *, int, int, StyleFlags_t)
{
}

// 0x392b00: in white, the rectangle given by its corners
void Appearance::DrawDesktopBackground(Renderer *r, int x, int y, int w, int h)
{
    if (m_pDesktopBackground != nullptr) {
        r->PushColor();
        r->SetColor(Color::WHITE);
        m_pDesktopBackground->SetLayout(x, y, w - x, h - y);
        m_pDesktopBackground->Paint(r);
        r->PopColor();
    }
}

// 0x406dcc: the checkerboard image repeated in 512 by 512 tiles (scaled up from the image, then by the factor) over
// the rectangle given by its corners
void Appearance::DrawTransparencyBackground(Renderer *r, int x, int y, int w, int h, float alpha)
{
    ImageData *image;
    if (m_pTransparency != nullptr && (image = m_pTransparency->GetImage()) != nullptr) {
        int width = w - x;
        int offsetY = 0;
        int imageWidth = (int)image->m_iWidth;
        int offsetX = 0;
        int imageHeight = (int)image->m_iHeight;
        r->PushClipState();
        r->SetClip(x, y, width, h - y, false);
        r->PushRasterTexScale();
        r->MultRasterTexScale(ceilf(512.0f / (float)imageWidth) * alpha, ceilf(512.0f / (float)imageHeight) * alpha);
        int unit = 0;
        r->SetTexture(unit, image);
        r->SetTextureWrapping((System::Rendering::TextureWrapping_t)0);
        while (offsetX < width && offsetY < h - y) {
            int tileX = x + offsetX;
            offsetX = offsetX + 0x200;
            r->DrawTexi(tileX, y + offsetY, 0x200, 0x200, 0, 0, image->m_iWidth.m_iValue, image->m_iHeight.m_iValue, 0, 0);
            if (width <= offsetX) {
                offsetY = offsetY + 0x200;
                offsetX = 0;
            }
        }
        r->PopRasterTexScale();
        r->PopClipState();
    }
}

// 0x392ba4: the rectangle is given by its corners
void Appearance::DrawFrameBorder(Renderer *r, int x, int y, int w, int h)
{
    if (m_pFrameBorder != nullptr) {
        m_pFrameBorder->SetLayout(x, y, w - x, h - y);
        m_pFrameBorder->Paint(r);
    }
}

// 0x392c00: the rectangle is given by its corners
void Appearance::DrawFrameBackground(Renderer *r, int x, int y, int w, int h)
{
    if (m_pFrameBackground != nullptr) {
        m_pFrameBackground->SetLayout(x, y, w - x, h - y);
        m_pFrameBackground->Paint(r);
    }
}

// 0x2b62d0
void Appearance::DrawGrinLogo(Renderer *, int, int, int, int)
{
}

// 0x392c5c: turned a full turn every 100 steps, the rectangle given by its corners
void Appearance::DrawGrinLoading(Renderer *r, int x, int y, int w, int h, int step)
{
    if (m_pGrinLoading == nullptr) {
        return;
    }
    m_pGrinLoading->SetLayout(x, y, w - x, h - y);
    m_pGrinLoading->SetLayoutAngle((float)((step % 100) * 0x168) / 100.0f);
    m_pGrinLoading->Paint(r);
}

// 0x40fec4: alternate rows of the list colours down the rectangle given by its corners
void Appearance::DrawGridBackground(Renderer *r, int x, int y, int w, int h, int size)
{
    r->PushColor();
    int rows = 0;
    if (size != 0) {
        rows = (h - y) / size;
    }
    for (unsigned int i = 0; (int)i <= rows; i++) {
        Color color = (i & 1) == 0 ? GetListAlternateBkgColor() : GetListBkgColor();
        r->SetColor(color);
        r->FillRect(x, y, w - x, size);
        y = y + size;
    }
    r->PopColor();
}

// 0x2b62dc
int Appearance::GetScrollBarSize()
{
    return 8;
}

// 0x2b62e4
bool Appearance::AutoHideScrollBar()
{
    return true;
}

// 0x392ce4: the arrow's tip at the point, the size given back from it
void Appearance::DrawPointerArrow(Renderer *r, int x, int y, int w, int h)
{
    if (m_pPointerArrow != nullptr) {
        m_pPointerArrow->SetPos(x - w, y - h);
        m_pPointerArrow->Paint(r);
    }
}

// 0x392d38: the arrow points left, or is turned for the other directions (the last one asked for wins)
void Appearance::DrawMenuArrow(Renderer *r, int x, int y, int w, int h, bool, bool right, bool up, bool down)
{
    if (m_pMenuArrow == nullptr) {
        return;
    }
    m_pMenuArrow->SetLayoutAngle(0.0f);
    if (down) {
        m_pMenuArrow->SetLayoutAngle(90.0f);
    } else if (up) {
        m_pMenuArrow->SetLayoutAngle(-90.0f);
    } else if (right) {
        m_pMenuArrow->SetLayoutAngle(180.0f);
    }
    m_pMenuArrow->SetLayout(x, y, w, h);
    m_pMenuArrow->Paint(r);
    m_pMenuArrow->SetLayoutAngle(0.0f);
}

// 0x2b62d4
void Appearance::DrawMenuCheck(Renderer *, int, int, int, int)
{
}

// 0x2b62d8
void Appearance::DrawCheckBox(Renderer *, int, int, int, int)
{
}

// 0x392e24: 14 by 14, whatever the size
void Appearance::DrawLock(Renderer *r, int x, int y, int)
{
    if (m_pLock != nullptr) {
        m_pLock->SetLayout(x, y, 0xe, 0xe);
        m_pLock->Paint(r);
    }
}

// 0x392e80: 14 by 14, whatever the size
void Appearance::DrawHidden(Renderer *r, int x, int y, int)
{
    if (m_pHidden != nullptr) {
        m_pHidden->SetLayout(x, y, 0xe, 0xe);
        m_pHidden->Paint(r);
    }
}

// 0x40ff8c: with no icon layer (the base appearance never makes one), a faint square and a line across
void Appearance::DrawMinusIcon(Renderer *r, int x, int y, int size)
{
    if (m_pMinusIcon == nullptr) {
        int line = size / 8;
        if (line == 0) {
            line = 1;
        }
        r->PushColor();
        Color color(r->m_Color);
        color.a = color.a / 3;
        r->SetColor(color);
        r->FillRect(x, y, size, line);
        r->FillRect(x, y + size + -1, size, line);
        r->FillRect(x, y + 1, line, size + -2);
        r->FillRect(x + size + -1, y + 1, line, size + -2);
        color.a = (unsigned char)(color.a * 3);
        r->SetColor(color);
        r->FillRect(x + line * 2, y + (size - line) / 2, (size - line) + line * -3, line);
        r->PopColor();
    } else {
        m_pMinusIcon->SetPos(x, y);
        m_pMinusIcon->Paint(r);
    }
}

// 0x4100f8: with no icon layer (the base appearance never makes one), a faint square and a cross
void Appearance::DrawPlusIcon(Renderer *r, int x, int y, int size)
{
    if (m_pPlusIcon == nullptr) {
        int line = size / 8;
        if (line == 0) {
            line = 1;
        }
        r->PushColor();
        Color color(r->m_Color);
        color.a = color.a / 3;
        r->SetColor(color);
        r->FillRect(x, y, size, line);
        r->FillRect(x, y + size + -1, size, line);
        r->FillRect(x, y + 1, line, size + -2);
        r->FillRect(x + size + -1, y + 1, line, size + -2);
        color.a = (unsigned char)(color.a * 3);
        r->SetColor(color);
        int middle = (size - line) / 2;
        int length = (size - line) + line * -3;
        r->FillRect(x + line * 2, y + middle, length, line);
        r->FillRect(x + middle, y + line * 2, line, length);
        r->PopColor();
    } else {
        m_pPlusIcon->SetPos(x, y);
        m_pPlusIcon->Paint(r);
    }
}

// 0x34572c: in the renderer's colour, the font scaled
void Appearance::DrawScaledText(Renderer *r, Font *font, const float &scale, StringUTF8 &text, const int &x, const int &y)
{
    TextRenderer renderer(font, 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
    renderer.m_Color = Color(r->m_Color);
    renderer.m_fScaleX = renderer.m_fBaseScaleX * scale;
    renderer.m_fScaleY = renderer.m_fBaseScaleY * scale;
    renderer.DrawStringLite((unsigned int *)text.GetBuffer(), (unsigned int)text.Length(), x, y, 0, 0x10001);
}

// 0x410280: the generic background layer at the rectangle (by its size), or a plain fill without one
void Appearance::DrawGenericBackground(Renderer *r, int x, int y, int w, int h)
{
    if (m_pGenericBackground != nullptr) {
        m_pGenericBackground->SetLayout(x, y, w, h);
        m_pGenericBackground->Paint(r);
        return;
    }
    r->FillRect(x, y, w, h);
}

// 0x392edc: in white, its corner at the point
void Appearance::DrawResizeIcon(Renderer *r, int x, int y)
{
    NineGridLayer *layer = m_pResizeIcon;
    if (layer != nullptr) {
        layer->SetColor(Color(Color::WHITE));
        int width = layer->GetWidth();
        int height = layer->GetHeight();
        int width2 = layer->GetWidth();
        int height2 = layer->GetHeight();
        layer->SetLayout(x - width, y - height, width2, height2);
        layer->Paint(r);
    }
}

// 0x392f88
void Appearance::DrawMoveIcon(Renderer *r, int x, int y)
{
    if (m_pMoveIcon != nullptr) {
        m_pMoveIcon->SetPos(x, y);
        m_pMoveIcon->Paint(r);
    }
}

// 0x392fd8
void Appearance::DrawCtxMenuIcon(Renderer *r, int x, int y)
{
    if (m_pCtxMenuIcon != nullptr) {
        m_pCtxMenuIcon->SetPos(x, y);
        m_pCtxMenuIcon->Paint(r);
    }
}

// 0x2d700c: 239, 247, 226
Color Appearance::GetInfoBoxColor()
{
    unsigned char rgb[3] = {0xef, 0xf7, 0xe2};
    return Color(rgb[0], rgb[1], rgb[2]);
}

// 0x344db4: style bit 4 (0x4) draws a dark shadow below and right of the text, bit 8 (0x8) a light and a dark
// outline, bit 16 (0x10) the other way round. The text itself is then drawn in the last colour used.
void Appearance::DrawText(Renderer *r, Font *font, int x, int y, String &text, StyleFlags_t f)
{
    if (font == nullptr) {
        return;
    }
    TextRenderer renderer(font, 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
    unsigned int flags = (unsigned int)f;
    if ((flags >> 2 & 1) != 0) {
        unsigned char grey[3] = {0x40, 0x40, 0x40};
        Color base(r->m_Color);
        unsigned char alpha = (unsigned char)ToInt((float)base.a / 2.2f);
        Color shadow(grey[0], grey[1], grey[2], alpha);
        renderer.m_Color = shadow;
        renderer.DrawStringLite(text, x + 1, y + 1, 0, 0x10001);
    } else if ((flags >> 3 & 1) != 0) {
        Color base(r->m_Color);
        Color first = base * 1.0f;
        first.a = first.a / 3;
        renderer.m_Color = first;
        renderer.DrawStringLite(text, x + -1, y + -1, 0, 0x10001);
        Color second = base * 0.25f;
        first = second;
        first.a = first.a >> 1;
        renderer.m_Color = first;
        renderer.DrawStringLite(text, x + 1, y + 1, 0, 0x10001);
    } else if ((flags >> 4 & 1) != 0) {
        Color base(r->m_Color);
        Color first = base * 1.0f;
        first.a = first.a / 6;
        renderer.m_Color = first;
        renderer.DrawStringLite(text, x + 1, y + 1, 0, 0x10001);
        Color second = base * 0.25f;
        first = second;
        first.a = first.a >> 2;
        renderer.m_Color = first;
        renderer.DrawStringLite(text, x + -1, y + -1, 0, 0x10001);
    }
    renderer.DrawStringLite(text, x, y, 0, 0x10001);
}

// 0x2db258
Color Appearance::GetListBkgColor()
{
    return Color(m_cListBkgColor);
}

// 0x2db284
Color Appearance::GetListAlternateBkgColor()
{
    return Color(m_cListAlternateBkgColor);
}

// 0x2db2b0
Color Appearance::GetListSeparatorColor()
{
    return Color(m_cListSeparatorColor);
}

// 0x2db2dc
Color Appearance::GetSelectionTxtColor()
{
    return Color(m_cSelectionTxtColor);
}

// 0x2db308
Color Appearance::GetSelectionBkgColor()
{
    return Color(m_cSelectionBkgColor);
}

// 0x2db360
Color Appearance::GetSelectionLightColor()
{
    return Color(m_cSelectionLightColor);
}

// 0x2db334
Color Appearance::GetDisabledColor()
{
    return Color(m_cDisabledColor);
}

// 0x2db38c
Color Appearance::GetStandardBkgColor()
{
    return Color(m_cStandardBkgColor);
}

// 0x2db3b8
Color Appearance::GetStandardTxtColor()
{
    return Color(m_cStandardTxtColor);
}

// 0x2db3e4
void Appearance::SetCreator(nwObject *creator)
{
    m_pCreator = (Widget *)creator;
}

// 0x2db3ec
Widget *Appearance::GetCreator()
{
    return m_pCreator;
}

} }
