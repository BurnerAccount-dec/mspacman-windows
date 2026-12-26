// apktest: a scripted run of layers (ColorLayer, ImageLayer, NineGridLayer, MomongaLayer, TextLayer) and layered
// widgets: properties, sizes, offsets, sprite parts by name, states with their own and shared layers, states moving on
// after a time, copying and deleting layers. The summary matches the one the game's own code gives for the same
// script, and so does a run of an appearance (its colours, fonts and the layers it cuts from its skin). Painting and
// text measuring are left out (they need a renderer and a font), and are compared elsewhere.
#pragma once
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ColorLayer.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Layers/MomongaLayer.h"
#include "NamcoWorks/Grin/Layers/NineGridLayer.h"
#include "NamcoWorks/Grin/Layers/TextLayer.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <new>
#include <string>
#include <vector>

namespace LayersCheck {

using namespace NamcoWorks;
using namespace NamcoWorks::Grin;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::StringUTF8;

static std::string out;
static bool logging = true;
static void L(const char *f, ...) { if (!logging) return; char b[2000]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); out += b; out += '\n'; }
static std::map<Container *, int> idx;
static std::vector<Widget *> items;
static std::vector<Layers::Layer *> layers;
static std::vector<bool> added;                 // given to a widget, which deletes it
static std::vector<Layers::Layer *> kept;       // taken out of every state and kept (by the script, deleted at the end)
static Layers::Layer *held;
static int I(const void *c) { if (!c) return -1; auto it = idx.find((Container *)c); return it == idx.end() ? -2 : it->second; }
static unsigned B(float f) { unsigned u; memcpy(&u, &f, 4); return u; }
static unsigned C4(const Color &c) { unsigned u; memcpy(&u, &c, 4); return u; }
static std::map<void *, int> iidx;
static std::vector<System::Importers::ImageData *> imgs;
static int II(const void *p) { if (!p) return -1; auto it = iidx.find((void *)p); return it == iidx.end() ? -2 : it->second; }
static std::map<void *, int> sidx;
static std::vector<MomongaSprite *> sprs;
static int SI(const void *p) { if (!p) return -1; auto it = sidx.find((void *)p); return it == sidx.end() ? -2 : it->second; }
static int addlayer(Layers::Layer *l) { int n = (int)layers.size(); layers.push_back(l); added.push_back(false); return n; }
static int ltype(Layers::Layer *l)
{
    if (l->IsKindOf(Layers::ColorLayer::CD)) return 0;
    if (l->IsKindOf(Layers::ImageLayer::CD)) return 1;
    if (l->IsKindOf(Layers::NineGridLayer::CD)) return 2;
    if (l->IsKindOf(Layers::MomongaLayer::CD)) return 3;
    if (l->IsKindOf(Layers::TextLayer::CD)) return 4;
    return 9;
}
// a layer by its kind and name
static std::string LN(Layers::Layer *l)
{
    if (!l) return "-";
    static const char *tn[] = {"C", "I", "N", "M", "T", "?", "?", "?", "?", "?"};
    return std::string(tn[ltype(l)]) + ":" + l->GetName().c_str();
}

struct TW : Widget {
    TW(const char *n) : Widget(n) {}
    ~TW() override { L("D %d", I(this)); auto it = idx.find(this); if (it != idx.end()) { items[it->second] = nullptr; idx.erase(it); } }
    void OnResize() override { L("Z %d", I(this)); Widget::OnResize(); }
    void OnParentResized() override { L("Q %d", I(this)); Widget::OnParentResized(); }
};

// An appearance that only gives no font, logging the font asked for
struct TestAppearance : Appearance {
    NamcoWorksApi::Types::String GetDescription() override { return NamcoWorksApi::Types::String("test"); }
    void InitFont(int, const char *, System::IO::FileType_t) override {}
    System::Importers::Font *GetFont(int i) override { L("AF %d", i); return nullptr; }
    void DrawWindowBorder(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawWindowBackground(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawWindowTitleBar(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawWidgetBorder(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawWidgetBackground(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawSeparatorHorizontal(Renderer *, int, int, int, StyleFlags_t) override {}
    void DrawSeparatorVertical(Renderer *, int, int, int, StyleFlags_t) override {}
    void DrawScrollBarHorizontal(Renderer *, int, int, int, int, int, int, StyleFlags_t) override {}
    void DrawScrollBarVertical(Renderer *, int, int, int, int, int, StyleFlags_t) override {}
    void DrawWidgetGlow(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawWindowGlow(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawRoundDot(Renderer *, int, int, int, int, StyleFlags_t, bool, Layers::NineGridLayer *, Layers::NineGridLayer *) override {}
    void DrawMenuBorder(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawMenuBackground(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawMenuItem(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawCheckBoxBackground(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawCheckBox(Renderer *, int, int, StyleFlags_t) override {}
    void DrawCheckBoxCheck(Renderer *, int, int, StyleFlags_t) override {}
    void DrawRadioBackground(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawRadioCircle(Renderer *, int, int, int, StyleFlags_t) override {}
    void DrawRadioDot(Renderer *, int, int, int, StyleFlags_t) override {}
    void DrawComboBoxBackground(Renderer *, int, int, int, int, StyleFlags_t) override {}
    void DrawSliderLineHorizontal(Renderer *, int, int, int, StyleFlags_t) override {}
    void DrawSliderLineVertical(Renderer *, int, int, int, StyleFlags_t) override {}
    void DrawSliderDot(Renderer *, int, int, StyleFlags_t) override {}
    void DrawDesktopBackground(Renderer *, int, int, int, int) override {}
    void DrawTransparencyBackground(Renderer *, int, int, int, int, float) override {}
    void DrawFrameBorder(Renderer *, int, int, int, int) override {}
    void DrawFrameBackground(Renderer *, int, int, int, int) override {}
    void DrawGrinLogo(Renderer *, int, int, int, int) override {}
    void DrawGrinLoading(Renderer *, int, int, int, int, int) override {}
    void DrawGridBackground(Renderer *, int, int, int, int, int) override {}
    int GetScrollBarSize() override { return 6; }
    bool AutoHideScrollBar() override { return false; }
    void DrawPointerArrow(Renderer *, int, int, int, int) override {}
    void DrawMenuArrow(Renderer *, int, int, int, int, bool, bool, bool, bool) override {}
    void DrawMenuCheck(Renderer *, int, int, int, int) override {}
    void DrawCheckBox(Renderer *, int, int, int, int) override {}
    void DrawLock(Renderer *, int, int, int) override {}
    void DrawHidden(Renderer *, int, int, int) override {}
    void DrawMinusIcon(Renderer *, int, int, int) override {}
    void DrawPlusIcon(Renderer *, int, int, int) override {}
    void DrawScaledText(Renderer *, System::Importers::Font *, const float &, StringUTF8 &, const int &, const int &) override {}
    void DrawGenericBackground(Renderer *, int, int, int, int) override {}
    void DrawResizeIcon(Renderer *, int, int) override {}
    void DrawMoveIcon(Renderer *, int, int) override {}
    void DrawCtxMenuIcon(Renderer *, int, int) override {}
    Color GetInfoBoxColor() override { return Color(); }
};

static TestAppearance *app;
static Desktop *desk;

static System::Reflection::nw_property *lprop(Layers::Layer *l, int k)
{
    System::Reflection::nw_property *base[] = {&l->m_iPositionX, &l->m_iPositionY, &l->m_iPositionWidth, &l->m_iPositionHeight, &l->m_sName,
                                               &l->m_fLayoutAngle, &l->m_ePaintBlending, &l->m_color, &l->m_bClientAreaPaint};
    if (k < 9) return base[k];
    k -= 9;
    switch (ltype(l)) {
    case 1: { Layers::ImageLayer *m = (Layers::ImageLayer *)l;
              System::Reflection::nw_property *p[] = {&m->m_ePaintMode, &m->m_sImageName, &m->m_iSourcePosX, &m->m_iSourcePosY, &m->m_iSourceWidth, &m->m_iSourceHeight};
              return p[k]; }
    case 2: { Layers::NineGridLayer *m = (Layers::NineGridLayer *)l;
              System::Reflection::nw_property *p[] = {&m->m_sImageName, &m->m_iSourcePosX, &m->m_iSourcePosY, &m->m_iSourceWidth, &m->m_iSourceHeight,
                  &m->m_iLeftOffset, &m->m_iRightOffset, &m->m_iTopOffset, &m->m_iBottomOffset, &m->m_bBorderLeftRightRepeated, &m->m_bBorderTopBottomRepeated,
                  &m->m_bBackgroundRepeated, &m->m_iRefferenceTextureWidth, &m->m_iRefferenceTextureHeight};
              return p[k]; }
    case 3: { Layers::MomongaLayer *m = (Layers::MomongaLayer *)l;
              System::Reflection::nw_property *p[] = {&m->m_sMomongaName, &m->m_nMomongaId, &m->m_sImageName, &m->m_sPaintAnim, &m->m_sPaintFrame,
                  &m->m_sPaintModule, &m->m_bLooping, &m->m_fAnimFramerate};
              return p[k]; }
    case 4: { Layers::TextLayer *m = (Layers::TextLayer *)l;
              System::Reflection::nw_property *p[] = {&m->m_sFontName, &m->m_iFontLetterSpacing, &m->m_iFontSpaceSpacing, &m->m_iFontSize, &m->m_sCaption,
                  &m->m_bIsDefaultTextLayer, &m->m_eFitMode, &m->m_eTextHAlign, &m->m_eTextVAlign};
              return p[k]; }
    }
    return nullptr;
}

static void dumplayer(int n, Layers::Layer *l)
{
    char b[2000]; int k = 0;
    nwRectT<int> r = l->m_Layout;
    k += snprintf(b + k, sizeof b - k, "LY %d t=%d %d,%d,%d,%d a=%08x bl=%d c=%08x cl=%d v=%d u=%d ow=%d n=%s", n, ltype(l), r.left, r.top, r.right, r.bottom,
                  B(l->m_fLayoutAngle.m_fValue), l->m_ePaintBlending.m_iValue, C4(l->m_color.m_Value), l->m_bClientAreaPaint.m_iValue,
                  l->m_bVisible, l->m_bUpdate, I(l->m_pOwner), l->m_sName.m_sValue.c_str());
    switch (ltype(l)) {
    case 1: { Layers::ImageLayer *m = (Layers::ImageLayer *)l;
              k += snprintf(b + k, sizeof b - k, " IM %d %s %d %d %d %d img=%d", m->m_ePaintMode.m_iValue, m->m_sImageName.m_sValue.c_str(), m->m_iSourcePosX.m_iValue,
                            m->m_iSourcePosY.m_iValue, m->m_iSourceWidth.m_iValue, m->m_iSourceHeight.m_iValue, II(m->m_pImage)); break; }
    case 2: { Layers::NineGridLayer *m = (Layers::NineGridLayer *)l;
              k += snprintf(b + k, sizeof b - k, " NG %s %d %d %d %d o=%d,%d,%d,%d r=%d,%d,%d ref=%d,%d s=%08x,%08x one=%d img=%d", m->m_sImageName.m_sValue.c_str(),
                            m->m_iSourcePosX.m_iValue, m->m_iSourcePosY.m_iValue, m->m_iSourceWidth.m_iValue, m->m_iSourceHeight.m_iValue, m->m_iLeftOffset.m_iValue,
                            m->m_iRightOffset.m_iValue, m->m_iTopOffset.m_iValue, m->m_iBottomOffset.m_iValue, m->m_bBorderLeftRightRepeated.m_iValue,
                            m->m_bBorderTopBottomRepeated.m_iValue, m->m_bBackgroundRepeated.m_iValue, m->m_iRefferenceTextureWidth.m_iValue,
                            m->m_iRefferenceTextureHeight.m_iValue, B(m->m_fScaleX), B(m->m_fScaleY), m->m_bScaleFromOnePixel, II(m->m_pImage)); break; }
    case 3: { Layers::MomongaLayer *m = (Layers::MomongaLayer *)l;
              k += snprintf(b + k, sizeof b - k, " MO spr=%d sh=%d a=%d f=%d m=%d s=%08x,%08x bd=%d,%d,%d,%d t=%lld fl=%d mn=%s id=%d im=%s an=%s fr=%s mo=%s lp=%d fps=%08x en=%x%x%x%x%x",
                            SI(m->m_pMomonga), m->m_bSharedMomonga, m->m_iAnim, m->m_iFrame, m->m_iModule, B(m->m_fScaleX), B(m->m_fScaleY), m->m_ModulesBound.left,
                            m->m_ModulesBound.top, m->m_ModulesBound.right, m->m_ModulesBound.bottom, 0LL, m->m_iPaintFlags.m_iValue,
                            m->m_sMomongaName.m_sValue.c_str(), m->m_nMomongaId.m_iValue, m->m_sImageName.m_sValue.c_str(), m->m_sPaintAnim.m_sValue.c_str(),
                            m->m_sPaintFrame.m_sValue.c_str(), m->m_sPaintModule.m_sValue.c_str(), m->m_bLooping.m_iValue, B(m->m_fAnimFramerate.m_fValue),
                            m->m_sPaintAnim.m_Flags >> 7 & 1, m->m_sPaintFrame.m_Flags >> 7 & 1, m->m_sPaintModule.m_Flags >> 7 & 1, m->m_bLooping.m_Flags >> 7 & 1,
                            m->m_fAnimFramerate.m_Flags >> 7 & 1); break; }
    case 4: { Layers::TextLayer *m = (Layers::TextLayer *)l;
              k += snprintf(b + k, sizeof b - k, " TX font=%d todo=%d fn=%s ls=%d sp=%d sz=%d cap=%s def=%d fit=%d h=%d v=%d", m->m_pFont ? 2 : 0,
                            m->m_bToDoUpdateSize, m->m_sFontName.m_sValue.c_str(), m->m_iFontLetterSpacing.m_iValue, m->m_iFontSpaceSpacing.m_iValue,
                            m->m_iFontSize.m_iValue, m->m_sCaption.m_sValue.c_str(), m->m_bIsDefaultTextLayer.m_iValue, m->m_eFitMode.m_iValue,
                            m->m_eTextHAlign.m_iValue, m->m_eTextVAlign.m_iValue); break; }
    }
    L("%s", b);
}

struct TLW : LayeredWidget {
    TLW(const char *n) : LayeredWidget(n) {}
    ~TLW() override { L("D %d", I(this)); auto it = idx.find(this); if (it != idx.end()) { items[it->second] = nullptr; idx.erase(it); } }
    void OnResize() override { L("Z %d", I(this)); LayeredWidget::OnResize(); }
    void OnParentResized() override { L("Q %d", I(this)); LayeredWidget::OnParentResized(); }
};

static int SLI(LayeredWidget *w, LayeredWidget::StateLayers *s)
{
    if (!s) return -1;
    for (int i = 0; i < w->m_StateLayers.m_nCount; i++) if (w->m_StateLayers[i] == s) return i;
    return -2;
}
static void dumplw(int n, LayeredWidget *w)
{
    std::string s;
    char b[600];
    snprintf(b, sizeof b, "LW %d cur=%u def=%u t=%lld todo=%d allow=%d cap=%s red=%d:", n, w->m_uCurrentState, w->m_uDefaultState, w->m_nStateTicks,
             w->m_bToDoAutosizeToLayers, w->m_bAllowAutosizeToLayers, w->m_sCaption.m_sValue.c_str(), w->m_StateRedirects.m_nCount);
    s += b;
    for (int i = 0; i < w->m_StateRedirects.m_nCount; i++) { snprintf(b, sizeof b, " %u", w->m_StateRedirects[i]); s += b; }
    snprintf(b, sizeof b, " sl=%d", w->m_StateLayers.m_nCount); s += b;
    for (int i = 0; i < w->m_StateLayers.m_nCount; i++) {
        LayeredWidget::StateLayers *sl = w->m_StateLayers[i];
        if (!sl) { s += " [-]"; continue; }
        snprintf(b, sizeof b, " [%s r=%d e=%lld o=%d", sl->m_sState.c_str(), sl->m_nReferences, sl->m_nExpireTime, I(sl->m_pOwner)); s += b;
        for (int j = 0; j < sl->m_Layers.m_nCount; j++) { s += " " + LN(sl->m_Layers[j]); }
        s += "]";
    }
    for (int i = 0; i < w->m_StateLayers.m_nCount; i++) {
        snprintf(b, sizeof b, " {%u %u %u}", w->m_pStateRedirs[i].m_uNextState, w->m_pStateRedirs[i].m_uRedirect, w->m_pStateRedirs[i].m_uExpireTime); s += b;
    }
    L("%s", s.c_str());
}

static void keepall(LayeredWidget *w)
{
    for (int i = 0; i < w->m_StateLayers.m_nCount; i++) {
        LayeredWidget::StateLayers *sl = w->m_StateLayers[i];
        if (!sl) continue;
        for (int j = 0; j < sl->m_Layers.m_nCount; j++) {
            bool known = false;
            for (Layers::Layer *k : kept) known = known || k == sl->m_Layers[j];
            if (!known) kept.push_back(sl->m_Layers[j]);
        }
    }
}

static std::vector<Appearance *> apps;
static void dumpng(const char *tag, Layers::NineGridLayer *m)
{
    if (!m) { L("%s -", tag); return; }
    L("%s %d,%d,%d,%d a=%08x c=%02x%02x%02x%02x n=%s src=%d,%d,%d,%d o=%d,%d,%d,%d r=%d,%d,%d img=%d", tag, m->m_Layout.left, m->m_Layout.top, m->m_Layout.right,
      m->m_Layout.bottom, B(m->m_fLayoutAngle.m_fValue), m->m_color.m_Value.r, m->m_color.m_Value.g, m->m_color.m_Value.b, m->m_color.m_Value.a,
      m->m_sImageName.m_sValue.c_str(), m->m_iSourcePosX.m_iValue, m->m_iSourcePosY.m_iValue, m->m_iSourceWidth.m_iValue, m->m_iSourceHeight.m_iValue,
      m->m_iLeftOffset.m_iValue, m->m_iRightOffset.m_iValue, m->m_iTopOffset.m_iValue, m->m_iBottomOffset.m_iValue, m->m_bBorderLeftRightRepeated.m_iValue,
      m->m_bBorderTopBottomRepeated.m_iValue, m->m_bBackgroundRepeated.m_iValue, II(m->m_pImage));
}
static Layers::NineGridLayer **appslots(Appearance *a, int k)
{
    Layers::NineGridLayer **p[] = {&a->m_pGenericBackground, &a->m_pPointerArrow, &a->m_pResizeIcon, &a->m_pMoveIcon, &a->m_pCtxMenuIcon, &a->m_pLock,
        &a->m_pHidden, &a->m_pPlusIcon, &a->m_pMinusIcon, &a->m_pWindowBackground, &a->m_pWidgetBackground, &a->m_pTransparency, &a->m_pDesktopBackground,
        &a->m_pWindowGlow, &a->m_pWidgetGlow, &a->m_pFrameBorder, &a->m_pFrameBackground, &a->m_pMenuArrow, &a->m_pRoundDot, &a->m_pRoundDotOn,
        &a->m_pGrinLoading, &a->m_pGrinLoading2};
    return p[k];
}
static void C(const char *t, Color c) { L("%s %02x%02x%02x%02x", t, c.r, c.g, c.b, c.a); }
static void dumpapp(int n, Appearance *a)
{
    L("AP %d cr=%d fonts=%d", n, I(a->m_pCreator), a->m_Fonts.m_nCount);
    C("c0", a->GetStandardBkgColor()); C("c1", a->GetStandardTxtColor()); C("c2", a->GetListBkgColor()); C("c3", a->GetListAlternateBkgColor());
    C("c4", a->GetListSeparatorColor()); C("c5", a->GetSelectionTxtColor()); C("c6", a->GetSelectionBkgColor()); C("c7", a->GetSelectionLightColor());
    C("c8", a->GetDisabledColor()); C("c9", a->GetInfoBoxColor());
    for (int k = 0; k < 22; k++) { char t[8]; snprintf(t, sizeof t, "L%d", k); dumpng(t, *appslots(a, k)); }
}
// a stand-in font, never used: the script only tells the appearance's fonts apart from none
static char fontStandIn;
static System::Importers::Font *font = (System::Importers::Font *)&fontStandIn;

static void Op(int op, int a, int b, int c, int d, int e, int f, const char *s)
{
    Widget *A = a >= 0 && a < (int)items.size() ? items[a] : nullptr;
    Widget *Bw = b >= 0 && b < (int)items.size() ? items[b] : nullptr;
    (void)Bw; (void)e; (void)f;
    switch (op) {
    case 0: { TW *w = new TW(s); int n = (int)items.size(); items.push_back(w); idx[w] = n; L("N %d", n); break; }
    case 1: A->SetParent(Bw); break;
    case 6: A->SetLayout(b, c, d, e); break;
    case 28: A->SetCaption(StringUTF8(s)); break;
    case 54: delete A; break;
    case 58: A->SetAppearance(b ? (Appearance *)app : nullptr); L("A %d", A->GetAppearance() == (Appearance *)app); break;
    case 71: { Layers::Layer *l = layers[a]; switch (b) {
        case 0: l->SetLayout(c, d, e, f); break;
        case 4: l->SetOwner(items[c]); break;
        } break; }
    case 100: { auto *im = (System::Importers::ImageData *)calloc(1, sizeof(System::Importers::ImageData)); im->m_iWidth.m_iValue = b; im->m_iHeight.m_iValue = c;
                int n = (int)imgs.size(); imgs.push_back(im); iidx[im] = n; L("NI %d", n); break; }
    case 101: { Layers::Layer *l = nullptr;
                switch (b) { case 0: l = new Layers::ColorLayer(); break; case 1: l = new Layers::ImageLayer(); break; case 2: l = new Layers::NineGridLayer(); break;
                             case 3: l = new Layers::MomongaLayer(); break; case 4: l = new Layers::TextLayer(nullptr); break; case 5: { unsigned cc = (unsigned)c; Color col; memcpy((void *)&col, &cc, 4); l = new Layers::ColorLayer(col); break; } }
                L("NL %d", addlayer(l)); break; }
    case 102: lprop(layers[a], b)->FromString(s); break;
    case 103: { Layers::Layer *l = layers[a]; int t = ltype(l);
        switch (b) {
        case 0: if (t == 1) ((Layers::ImageLayer *)l)->m_pImage = c < 0 ? nullptr : imgs[c]; else ((Layers::NineGridLayer *)l)->SetImage(c < 0 ? nullptr : imgs[c]); break;
        case 1: ((Layers::NineGridLayer *)l)->m_fScaleX = (float)c / 8.0f; ((Layers::NineGridLayer *)l)->m_fScaleY = (float)d / 8.0f; break;
        case 2: ((Layers::NineGridLayer *)l)->SetScaleFromOnePixel(c != 0); break;
        case 3: { int an = d, fr = e, mo = f; ((Layers::MomongaLayer *)l)->SetParameters(sprs[c], an, fr, mo); ((Layers::MomongaLayer *)l)->m_bSharedMomonga = true; break; }
        case 4: ((Layers::MomongaLayer *)l)->SetScale((float)c / 8.0f, (float)d / 8.0f); break;
        case 6: ((Layers::NineGridLayer *)l)->SetTextureCoordinates(c, d, e, f); break;
        case 7: ((Layers::NineGridLayer *)l)->SetOffsets(c, d, e, f); break;
        case 8: ((Layers::NineGridLayer *)l)->SetRefferenceTextureSize(c, d); break;
        case 9: { nwRectT<int> r = ((Layers::NineGridLayer *)l)->GetOffsets(c != 0); L("GO %d %d %d %d", r.left, r.top, r.right, r.bottom); break; }
        case 10: ((Layers::ImageLayer *)l)->SetTextureCoordinates(c, d, e, f); break;
        case 11: ((Layers::ImageLayer *)l)->FitToImage(); break;
        case 12: ((Layers::ImageLayer *)l)->SetPaintMode(c); break;
        case 15: l->UpdateSize(); break;
        case 17: L("HM %d", ((Layers::MomongaLayer *)l)->HasModuleWithPrefix(s)); break;
        case 19: ((Layers::MomongaLayer *)l)->ResetAnimTimer(); break;
        case 20: L("DS %s", l->GetDescription().c_str()); break;
        case 21: { Layers::TextLayer *m = (Layers::TextLayer *)l; System::Importers::Font *ff = m->GetFont(); L("FS %d %d", m->GetFontSize(), ff ? 2 : 0); break; }
        case 22:
                 if (t == 1) L("IV %d %d", ((Layers::ImageLayer *)l)->IsValid(), II(((Layers::ImageLayer *)l)->GetImage()));
                 else if (t == 2) L("IV %d %d", ((Layers::NineGridLayer *)l)->IsValid(), II(((Layers::NineGridLayer *)l)->GetImage()));
                 else L("IV %d %d %d", ((Layers::MomongaLayer *)l)->IsValid(), SI(((Layers::MomongaLayer *)l)->GetMomonga()), II(((Layers::MomongaLayer *)l)->GetImage()));
                 break;
        case 23: ((Layers::MomongaLayer *)l)->m_iPaintFlags.m_iValue = c; break;
        case 25: ((Layers::MomongaLayer *)l)->m_iAnim = c; ((Layers::MomongaLayer *)l)->m_iFrame = d; ((Layers::MomongaLayer *)l)->m_iModule = e; break;
        } break; }
    case 104: dumplayer(a, layers[a]); break;
    case 106: { auto *m = new System::Importers::Momonga::MomongaSprite();
                static const char *mn[] = {"btn_a", "btn_b", "icon_x"}; static const char *fn[] = {"f0", "f1"}; static const char *an[] = {"idle", "run"};
                m->m_nModules = 3; m->m_pModuleX = new short[3]; m->m_pModuleY = new short[3]; m->m_pModuleWidth = new short[3]; m->m_pModuleHeight = new short[3];
                m->m_ppModuleNames = new char *[3];
                for (int i = 0; i < 3; i++) { m->m_pModuleX[i] = (short)(i * 10 + b); m->m_pModuleY[i] = (short)(i * 5); m->m_pModuleWidth[i] = (short)(8 + i * 4 + b);
                    m->m_pModuleHeight[i] = (short)(6 + i * 3); m->m_ppModuleNames[i] = (char *)mn[i]; }
                m->m_nFrames = 2; m->m_pFrameWidth = new short[2]; m->m_pFrameHeight = new short[2]; m->m_pFramePosX = new short[2]; m->m_pFramePosY = new short[2];
                m->m_ppFrameNames = new char *[2];
                for (int i = 0; i < 2; i++) { m->m_pFrameWidth[i] = (short)(20 + i * 7 + b); m->m_pFrameHeight[i] = (short)(15 + i * 9); m->m_pFramePosX[i] = (short)(-3 - i);
                    m->m_pFramePosY[i] = (short)(-2 * i + b); m->m_ppFrameNames[i] = (char *)fn[i]; }
                m->m_nAnims = 2; m->m_pAnimLength = new short[2]; m->m_ppAnimFrames = new short *[2]; m->m_ppAnimFrameX = new short *[2]; m->m_ppAnimFrameY = new short *[2];
                m->m_ppAnimNames = new char *[2];
                for (int i = 0; i < 2; i++) { int n = 3 - i; m->m_pAnimLength[i] = (short)n; m->m_ppAnimFrames[i] = new short[4]; m->m_ppAnimFrameX[i] = new short[4]; m->m_ppAnimFrameY[i] = new short[4];
                    for (int j = 0; j < 4; j++) { m->m_ppAnimFrames[i][j] = (short)((i + j) % 2); m->m_ppAnimFrameX[i][j] = (short)(j * 2 - i); m->m_ppAnimFrameY[i][j] = (short)(j + b); }
                    m->m_ppAnimNames[i] = (char *)an[i]; }
                m->m_pImage = imgs.empty() ? nullptr : imgs[0];
                int n = (int)sprs.size(); sprs.push_back(m); sidx[m] = n; L("NS %d", n); break; }
    case 110: { TLW *w = new TLW(s); int n = (int)items.size(); items.push_back(w); idx[w] = n; L("N %d", n); break; }
    case 111: ((LayeredWidget *)A)->InitStateLayers((unsigned)b, (unsigned)c); break;
    case 112: { int n = b; auto *st = new LayeredWidget::_tStateRedir[n > 0 ? n : 1];
                const char *p = s;
                for (int i = 0; i < n; i++) { unsigned nx, rd, ex; sscanf(p, "%u,%u,%u", &nx, &rd, &ex); st[i].m_uNextState = nx; st[i].m_uRedirect = rd; st[i].m_uExpireTime = ex;
                    char nm[16]; snprintf(nm, sizeof nm, "S%d", i); st[i].m_sName = nm; p = strchr(p, ';'); p = p ? p + 1 : ""; }
                ((LayeredWidget *)A)->InitStateLayers(st, (unsigned)n, (unsigned)c); delete[] st; break; }
    case 113: { LayeredWidget *w = (LayeredWidget *)A; L("CS %d", SLI(w, w->CreateStateLayersAt((unsigned)b))); break; }
    case 114: ((LayeredWidget *)A)->DeleteStateLayersAt((unsigned)b); break;
    case 115: ((LayeredWidget *)A)->AddLayer(layers[b], (unsigned)c); added[b] = true; break;
    case 116: { LayeredWidget *w = (LayeredWidget *)A; Layers::Layer *l = nullptr;
                switch (b) { case 1: l = w->AddImageLayer(s, (unsigned)c); break; case 2: l = w->AddNineGridLayer(s, (unsigned)c); break;
                             case 3: l = w->AddMomongaLayer(s, (unsigned)c); break; case 4: l = w->AddTextLayer(s, (unsigned)c); break; }
                L("NL %d", addlayer(l)); added.back() = true; break; }
    case 117: { LayeredWidget *w = (LayeredWidget *)A;
                switch (b) { case 1: w->CreateImageLayers(s, (unsigned)c); break; case 2: w->CreateNineGridLayers(s, (unsigned)c); break;
                             case 3: w->CreateMomongaLayers(s, (unsigned)c); break; case 4: w->CreateTextLayers(s, (unsigned)c); break; } break; }
    case 118: { LayeredWidget *w = (LayeredWidget *)A; L("CP %d", SLI(w, w->CopyStateLayers((unsigned)b, (unsigned)c, d < 0 ? nullptr : (LayeredWidget *)items[d]))); break; }
    case 120: if (b != 0) keepall((LayeredWidget *)A); ((LayeredWidget *)A)->DeleteAllLayers(b != 0); break;
    case 121: { LayeredWidget *w = (LayeredWidget *)A;
        switch (b) {
        case 0: w->SwitchToState((unsigned)c); break;
        case 1: w->SetStateExpireTime((unsigned)c, d); break;
        case 2: w->AllowAutosizeToLayers(c != 0); break;
        case 3: w->SetToDoAutosizeToLayers(); break;
        case 4: w->AutosizeToLayers(); break;
        case 5: { nwRectT<int> r(7, 7, 7, 7); w->ComputeLayersBound(r); L("LB %d %d %d %d", r.left, r.top, r.right, r.bottom); break; }
        case 6: { int i = c; L("GL %s", LN(w->GetLayer(i, (unsigned)d)).c_str()); break; }
        case 7: { NamcoWorksApi::Types::nwPointT<int> pt; pt.x = c; pt.y = d; L("GL %s", LN(w->GetLayer(pt, (unsigned)e)).c_str()); break; }
        case 8: L("GL %s", LN(w->GetLayer(s, (unsigned)c)).c_str()); break;
        case 9: L("LC %d", w->GetLayersCount((unsigned)c)); break;
        case 10: L("GL %s", LN(w->GetDefaultTextLayer((unsigned)c)).c_str()); break;
        case 11: L("SS %s", w->GetStateStr((unsigned)c)); break;
        case 12: L("LK %d", w->LinkBetween((unsigned)c, (unsigned)d)); break;
        case 13: L("SD %d", SLI(w, w->GetStateLayersDirectAt((unsigned)c))); break;
        case 14: L("SA %d", SLI(w, w->GetStateLayersAt((unsigned)c))); break;
        case 15: keepall(w); w->RemoveAllLayers(); break;
        } break; }
    case 122: L("UP %d", A->OnUpdate(b)); break;
    case 123: dumplw(a, (LayeredWidget *)A); break;
    case 124: { int i = c; lprop(((LayeredWidget *)A)->GetLayer(i, (unsigned)b), d)->FromString(s); break; }
    case 126: { int i = c; held = ((LayeredWidget *)A)->GetLayer(i, (unsigned)b); ((LayeredWidget *)A)->DeleteLayer(held, (unsigned)b); break; }
    case 127: ((LayeredWidget *)A)->AddLayer(held, (unsigned)b); break;
    case 130: { Appearance *ap = b ? new Appearance(items[c]) : new Appearance(); apps.push_back(ap); L("NA %d", (int)apps.size() - 1); break; }
    case 131: apps[a]->InitLayers(NamcoWorksApi::Types::String(s)); break;
    case 132: for (int k = 0; k < 22; k++) { Layers::NineGridLayer *m = *appslots(apps[a], k); if (m) m->SetImage(imgs[(k + b) % (int)imgs.size()]); } break;
    case 133: dumpapp(a, apps[a]); break;
    case 134: { Appearance *ap = apps[a];
        switch (b) {
        case 0x190: L("SB %d %d", ap->GetScrollBarSize(), ap->AutoHideScrollBar()); break;
        case 0x88: L("AF2 %d", ap->GetFont(c) ? 1 : 0); break;
        case 0x28: L("DS %s", ap->GetDescription().c_str()); break;
        case 3: ap->m_Fonts[c] = d ? font : nullptr; break;
        case 5: ap->DeleteInternalLayers(); break;
        } break; }
    case 135: delete apps[a]; apps[a] = nullptr; break;
    }
}

struct Step { int op, a, b, c, d, e, f; const char *s; };
static const Step script[] = {
    {0, -1, 0, 0, 0, 0, 0, "Owner"}, {58, 0, 1, 0, 0, 0, 0, ""}, {6, 0, 10, 20, 200, 100, 0, ""},
    {100, -1, 64, 32, 0, 0, 0, ""}, {100, -1, 30, 90, 0, 0, 0, ""}, {106, -1, 0, 0, 0, 0, 0, ""},
    {106, -1, 3, 0, 0, 0, 0, ""}, {101, -1, 0, 0, 0, 0, 0, ""}, {101, -1, 1, 0, 0, 0, 0, ""},
    {101, -1, 2, 0, 0, 0, 0, ""}, {101, -1, 3, 0, 0, 0, 0, ""}, {101, -1, 4, 0, 0, 0, 0, ""},
    {101, -1, 5, 287454020, 0, 0, 0, ""}, {104, 0, 0, 0, 0, 0, 0, ""}, {104, 1, 0, 0, 0, 0, 0, ""},
    {104, 2, 0, 0, 0, 0, 0, ""}, {104, 3, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""},
    {104, 5, 0, 0, 0, 0, 0, ""}, {103, 0, 20, 0, 0, 0, 0, ""}, {103, 1, 20, 0, 0, 0, 0, ""},
    {103, 2, 20, 0, 0, 0, 0, ""}, {103, 3, 20, 0, 0, 0, 0, ""}, {103, 4, 20, 0, 0, 0, 0, ""},
    {103, 5, 20, 0, 0, 0, 0, ""}, {71, 0, 0, 5, 6, 50, 40, ""}, {71, 5, 0, 0, 0, 10, 10, ""},
    {71, 1, 0, 0, 0, 100, 50, ""}, {103, 1, 22, 0, 0, 0, 0, ""}, {103, 1, 0, 0, 0, 0, 0, ""},
    {103, 1, 22, 0, 0, 0, 0, ""}, {103, 1, 12, 0, 0, 0, 0, ""}, {104, 1, 0, 0, 0, 0, 0, ""},
    {103, 1, 10, 2, 3, 0, 0, ""}, {104, 1, 0, 0, 0, 0, 0, ""}, {103, 1, 10, 0, 0, 0, 5, ""},
    {103, 1, 12, 1, 0, 0, 0, ""}, {104, 1, 0, 0, 0, 0, 0, ""}, {103, 1, 10, 2, 3, 0, 0, ""},
    {104, 1, 0, 0, 0, 0, 0, ""}, {103, 1, 10, 0, 0, 0, 5, ""}, {103, 1, 12, 2, 0, 0, 0, ""},
    {104, 1, 0, 0, 0, 0, 0, ""}, {103, 1, 10, 2, 3, 0, 0, ""}, {104, 1, 0, 0, 0, 0, 0, ""},
    {103, 1, 10, 0, 0, 0, 5, ""}, {103, 1, 12, 3, 0, 0, 0, ""}, {104, 1, 0, 0, 0, 0, 0, ""},
    {103, 1, 10, 2, 3, 0, 0, ""}, {104, 1, 0, 0, 0, 0, 0, ""}, {103, 1, 10, 0, 0, 0, 5, ""},
    {103, 1, 12, 4, 0, 0, 0, ""}, {104, 1, 0, 0, 0, 0, 0, ""}, {103, 1, 10, 2, 3, 0, 0, ""},
    {104, 1, 0, 0, 0, 0, 0, ""}, {103, 1, 10, 0, 0, 0, 5, ""}, {103, 1, 11, 0, 0, 0, 0, ""},
    {104, 1, 0, 0, 0, 0, 0, ""}, {102, 1, 9, 0, 0, 0, 0, "Repeated"}, {102, 1, 10, 0, 0, 0, 0, "none.png"},
    {104, 1, 0, 0, 0, 0, 0, ""}, {102, 1, 0, 0, 0, 0, 0, "12"}, {102, 1, 3, 0, 0, 0, 0, "77"},
    {104, 1, 0, 0, 0, 0, 0, ""}, {103, 1, 20, 0, 0, 0, 0, ""}, {71, 2, 0, 0, 0, 90, 60, ""},
    {103, 2, 0, 0, 0, 0, 0, ""}, {102, 2, 9, 0, 0, 0, 0, "frame.png"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 9, 0, 0, 0, 0, ""}, {103, 2, 9, 1, 0, 0, 0, ""}, {104, 2, 0, 0, 0, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 0, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 8, 8, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 12, 6, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "No"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "No"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "No"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, 12, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 10, -1, 8, 9, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, -1, -1, 0, 0, ""},
    {103, 2, 2, 1, 0, 0, 0, ""}, {103, 2, 1, 5, 11, 0, 0, ""}, {102, 2, 18, 0, 0, 0, 0, "Yes"},
    {102, 2, 19, 0, 0, 0, 0, "Yes"}, {102, 2, 20, 0, 0, 0, 0, "Yes"}, {103, 2, 7, 3, 3, 40, 40, ""},
    {103, 2, 8, 32, 45, 0, 0, ""}, {103, 2, 9, 0, 0, 0, 0, ""}, {103, 2, 9, 1, 0, 0, 0, ""},
    {103, 2, 6, 3, 4, 20, 30, ""}, {104, 2, 0, 0, 0, 0, 0, ""}, {103, 2, 8, 0, 0, 0, 0, ""},
    {103, 2, 6, 0, 0, 0, 0, ""}, {104, 2, 0, 0, 0, 0, 0, ""}, {102, 2, 9, 0, 0, 0, 0, ""},
    {103, 2, 22, 0, 0, 0, 0, ""}, {103, 2, 20, 0, 0, 0, 0, ""}, {103, 3, 22, 0, 0, 0, 0, ""},
    {103, 3, 15, 0, 0, 0, 0, ""}, {104, 3, 0, 0, 0, 0, 0, ""}, {103, 3, 3, 0, 0, -1, -1, ""},
    {104, 3, 0, 0, 0, 0, 0, ""}, {103, 3, 15, 0, 0, 0, 0, ""}, {104, 3, 0, 0, 0, 0, 0, ""},
    {104, 3, 0, 0, 0, 0, 0, ""}, {104, 3, 0, 0, 0, 0, 0, ""}, {103, 3, 4, 12, 4, 0, 0, ""},
    {103, 3, 3, 1, -1, 1, -1, ""}, {104, 3, 0, 0, 0, 0, 0, ""}, {103, 3, 15, 0, 0, 0, 0, ""},
    {103, 3, 3, 0, -1, -1, 2, ""}, {104, 3, 0, 0, 0, 0, 0, ""}, {103, 3, 15, 0, 0, 0, 0, ""},
    {71, 3, 0, 0, 0, 40, 30, ""}, {103, 3, 17, 0, 0, 0, 0, "btn"}, {104, 3, 0, 0, 0, 0, 0, ""},
    {103, 3, 17, 0, 0, 0, 0, "icon"}, {103, 3, 17, 0, 0, 0, 0, "zz"}, {102, 3, 12, 0, 0, 0, 0, "run"},
    {104, 3, 0, 0, 0, 0, 0, ""}, {102, 3, 12, 0, 0, 0, 0, "nope"}, {104, 3, 0, 0, 0, 0, 0, ""},
    {102, 3, 13, 0, 0, 0, 0, "f1"}, {104, 3, 0, 0, 0, 0, 0, ""}, {102, 3, 14, 0, 0, 0, 0, "btn_b"},
    {104, 3, 0, 0, 0, 0, 0, ""}, {102, 3, 14, 0, 0, 0, 0, "con"}, {104, 3, 0, 0, 0, 0, 0, ""},
    {102, 3, 14, 0, 0, 0, 0, "qq"}, {104, 3, 0, 0, 0, 0, 0, ""}, {102, 3, 12, 0, 0, 0, 0, "idle"},
    {102, 3, 15, 0, 0, 0, 0, "No"}, {104, 3, 0, 0, 0, 0, 0, ""}, {102, 3, 16, 0, 0, 0, 0, "50"},
    {104, 3, 0, 0, 0, 0, 0, ""}, {102, 3, 15, 0, 0, 0, 0, "Yes"}, {102, 3, 12, 0, 0, 0, 0, "idle"},
    {104, 3, 0, 0, 0, 0, 0, ""}, {103, 3, 23, 5, 0, 0, 0, ""}, {102, 3, 9, 0, 0, 0, 0, "thing.mmg"},
    {104, 3, 0, 0, 0, 0, 0, ""}, {102, 3, 11, 0, 0, 0, 0, "img.png"}, {104, 3, 0, 0, 0, 0, 0, ""},
    {102, 3, 10, 0, 0, 0, 0, "7"}, {103, 3, 20, 0, 0, 0, 0, ""}, {103, 3, 25, -1, -1, -1, 0, ""},
    {103, 3, 15, 0, 0, 0, 0, ""}, {104, 3, 0, 0, 0, 0, 0, ""}, {103, 3, 19, 0, 0, 0, 0, ""},
    {104, 3, 0, 0, 0, 0, 0, ""}, {103, 4, 21, 0, 0, 0, 0, ""}, {71, 4, 4, 0, 0, 0, 0, ""},
    {103, 4, 21, 0, 0, 0, 0, ""}, {103, 4, 21, 0, 0, 0, 0, ""}, {102, 4, 13, 0, 0, 0, 0, "Hello"},
    {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 21, 0, 0, 0, 0, ""},
    {102, 4, 12, 0, 0, 0, 0, "18"}, {103, 4, 21, 0, 0, 0, 0, ""}, {102, 4, 15, 0, 0, 0, 0, "None"},
    {102, 4, 16, 0, 0, 0, 0, "Left"}, {102, 4, 17, 0, 0, 0, 0, "Center"}, {71, 4, 0, 3, 4, 30, 25, ""},
    {102, 4, 13, 0, 0, 0, 0, "Some text 0"}, {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""},
    {103, 4, 15, 0, 0, 0, 0, ""}, {102, 4, 15, 0, 0, 0, 0, "None"}, {102, 4, 16, 0, 0, 0, 0, "Right"},
    {102, 4, 17, 0, 0, 0, 0, "Bottom"}, {71, 4, 0, 3, 4, 30, 25, ""}, {102, 4, 13, 0, 0, 0, 0, "Some text 0"},
    {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 15, 0, 0, 0, 0, ""},
    {102, 4, 15, 0, 0, 0, 0, "None"}, {102, 4, 16, 0, 0, 0, 0, "Center"}, {102, 4, 17, 0, 0, 0, 0, "Top"},
    {71, 4, 0, 3, 4, 30, 25, ""}, {102, 4, 13, 0, 0, 0, 0, "Some text 0"}, {104, 4, 0, 0, 0, 0, 0, ""},
    {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 15, 0, 0, 0, 0, ""}, {102, 4, 15, 0, 0, 0, 0, "Auto-fit on X"},
    {102, 4, 16, 0, 0, 0, 0, "Left"}, {102, 4, 17, 0, 0, 0, 0, "Center"}, {71, 4, 0, 3, 4, 50, 25, ""},
    {102, 4, 13, 0, 0, 0, 0, "Some text 1"}, {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""},
    {103, 4, 15, 0, 0, 0, 0, ""}, {102, 4, 15, 0, 0, 0, 0, "Auto-fit on X"}, {102, 4, 16, 0, 0, 0, 0, "Right"},
    {102, 4, 17, 0, 0, 0, 0, "Bottom"}, {71, 4, 0, 3, 4, 50, 25, ""}, {102, 4, 13, 0, 0, 0, 0, "Some text 1"},
    {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 15, 0, 0, 0, 0, ""},
    {102, 4, 15, 0, 0, 0, 0, "Auto-fit on X"}, {102, 4, 16, 0, 0, 0, 0, "Center"}, {102, 4, 17, 0, 0, 0, 0, "Top"},
    {71, 4, 0, 3, 4, 50, 25, ""}, {102, 4, 13, 0, 0, 0, 0, "Some text 1"}, {104, 4, 0, 0, 0, 0, 0, ""},
    {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 15, 0, 0, 0, 0, ""}, {102, 4, 15, 0, 0, 0, 0, "Auto-fit on Y"},
    {102, 4, 16, 0, 0, 0, 0, "Left"}, {102, 4, 17, 0, 0, 0, 0, "Center"}, {71, 4, 0, 3, 4, 70, 25, ""},
    {102, 4, 13, 0, 0, 0, 0, "Some text 2"}, {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""},
    {103, 4, 15, 0, 0, 0, 0, ""}, {102, 4, 15, 0, 0, 0, 0, "Auto-fit on Y"}, {102, 4, 16, 0, 0, 0, 0, "Right"},
    {102, 4, 17, 0, 0, 0, 0, "Bottom"}, {71, 4, 0, 3, 4, 70, 25, ""}, {102, 4, 13, 0, 0, 0, 0, "Some text 2"},
    {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 15, 0, 0, 0, 0, ""},
    {102, 4, 15, 0, 0, 0, 0, "Auto-fit on Y"}, {102, 4, 16, 0, 0, 0, 0, "Center"}, {102, 4, 17, 0, 0, 0, 0, "Top"},
    {71, 4, 0, 3, 4, 70, 25, ""}, {102, 4, 13, 0, 0, 0, 0, "Some text 2"}, {104, 4, 0, 0, 0, 0, 0, ""},
    {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 15, 0, 0, 0, 0, ""}, {102, 4, 15, 0, 0, 0, 0, "Crop layout to text"},
    {102, 4, 16, 0, 0, 0, 0, "Left"}, {102, 4, 17, 0, 0, 0, 0, "Center"}, {71, 4, 0, 3, 4, 90, 25, ""},
    {102, 4, 13, 0, 0, 0, 0, "Some text 3"}, {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""},
    {103, 4, 15, 0, 0, 0, 0, ""}, {102, 4, 15, 0, 0, 0, 0, "Crop layout to text"}, {102, 4, 16, 0, 0, 0, 0, "Right"},
    {102, 4, 17, 0, 0, 0, 0, "Bottom"}, {71, 4, 0, 3, 4, 90, 25, ""}, {102, 4, 13, 0, 0, 0, 0, "Some text 3"},
    {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 15, 0, 0, 0, 0, ""},
    {102, 4, 15, 0, 0, 0, 0, "Crop layout to text"}, {102, 4, 16, 0, 0, 0, 0, "Center"},
    {102, 4, 17, 0, 0, 0, 0, "Top"}, {71, 4, 0, 3, 4, 90, 25, ""}, {102, 4, 13, 0, 0, 0, 0, "Some text 3"},
    {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 15, 0, 0, 0, 0, ""},
    {28, 0, 0, 0, 0, 0, 0, "Caption!"}, {102, 4, 14, 0, 0, 0, 0, "Yes"}, {102, 4, 13, 0, 0, 0, 0, "x"},
    {104, 4, 0, 0, 0, 0, 0, ""}, {104, 4, 0, 0, 0, 0, 0, ""}, {102, 4, 9, 0, 0, 0, 0, "f.fnt"},
    {104, 4, 0, 0, 0, 0, 0, ""}, {103, 4, 20, 0, 0, 0, 0, ""}, {102, 4, 13, 0, 0, 0, 0, ""},
    {103, 4, 20, 0, 0, 0, 0, ""}, {110, -1, 0, 0, 0, 0, 0, "LW"}, {123, 1, 0, 0, 0, 0, 0, ""},
    {58, 1, 1, 0, 0, 0, 0, ""}, {6, 1, 5, 5, 100, 80, 0, ""}, {1, 1, 0, 0, 0, 0, 0, ""}, {123, 1, 0, 0, 0, 0, 0, ""},
    {121, 1, 11, 0, 0, 0, 0, ""}, {121, 1, 11, 3, 0, 0, 0, ""}, {121, 1, 13, 0, 0, 0, 0, ""},
    {121, 1, 14, 0, 0, 0, 0, ""}, {121, 1, 9, 0, 0, 0, 0, ""}, {121, 1, 5, 0, 0, 0, 0, ""},
    {115, 1, 0, 0, 0, 0, 0, ""}, {115, 1, 1, 0, 0, 0, 0, ""}, {123, 1, 0, 0, 0, 0, 0, ""},
    {121, 1, 5, 0, 0, 0, 0, ""}, {121, 1, 6, 1, 0, 0, 0, ""}, {121, 1, 6, 5, 0, 0, 0, ""},
    {121, 1, 7, 10, 10, 0, 0, ""}, {121, 1, 7, 99, 99, 0, 0, ""}, {121, 1, 8, 0, 0, 0, 0, "Layer"},
    {121, 1, 8, 0, 0, 0, 0, "q"}, {121, 1, 10, 0, 0, 0, 0, ""}, {122, 1, 16, 0, 0, 0, 0, ""},
    {104, 0, 0, 0, 0, 0, 0, ""}, {104, 1, 0, 0, 0, 0, 0, ""}, {111, 1, 3, 0, 0, 0, 0, ""},
    {123, 1, 0, 0, 0, 0, 0, ""}, {116, 1, 4, 0, 0, 0, 0, "Play"}, {116, 1, 1, 1, 0, 0, 0, "bg"},
    {123, 1, 0, 0, 0, 0, 0, ""}, {121, 1, 0, 1, 0, 0, 0, ""}, {123, 1, 0, 0, 0, 0, 0, ""},
    {121, 1, 0, 2, 0, 0, 0, ""}, {113, 1, 2, 0, 0, 0, 0, ""}, {123, 1, 0, 0, 0, 0, 0, ""},
    {114, 1, 2, 0, 0, 0, 0, ""}, {123, 1, 0, 0, 0, 0, 0, ""}, {114, 1, 1, 0, 0, 0, 0, ""},
    {123, 1, 0, 0, 0, 0, 0, ""}, {114, 1, 0, 0, 0, 0, 0, ""}, {123, 1, 0, 0, 0, 0, 0, ""},
    {110, -1, 0, 0, 0, 0, 0, "LW2"}, {58, 2, 1, 0, 0, 0, 0, ""}, {6, 2, 0, 0, 60, 40, 0, ""},
    {112, 2, 4, 1, 0, 0, 0, "1,1,10;2,1,20;0,2,30;3,3,0"}, {123, 2, 0, 0, 0, 0, 0, ""}, {121, 2, 12, 0, 1, 0, 0, ""},
    {121, 2, 12, 2, 1, 0, 0, ""}, {121, 2, 12, 1, 0, 0, 0, ""}, {121, 2, 12, 3, 3, 0, 0, ""},
    {117, 2, 1, 1, 0, 0, 0, "a.png;b.png"}, {117, 2, 3, 2, 0, 0, 0, "m1"}, {117, 2, 4, 3, 0, 0, 0, "Hi;There;You"},
    {117, 2, 2, 0, 0, 0, 0, "n.png"}, {123, 2, 0, 0, 0, 0, 0, ""}, {122, 2, 5, 0, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {122, 2, 8, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {122, 2, 12, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {122, 2, 25, 0, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {122, 2, 31, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {121, 2, 1, 0, 3, 0, 0, ""}, {121, 2, 1, 9, 3, 0, 0, ""}, {122, 2, 2, 0, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {121, 2, 9, 1, 0, 0, 0, ""}, {121, 2, 9, 2, 0, 0, 0, ""},
    {121, 2, 10, 3, 0, 0, 0, ""}, {124, 2, 3, 0, 14, 0, 0, "Yes"}, {121, 2, 10, 3, 0, 0, 0, ""},
    {121, 2, 11, 2, 0, 0, 0, ""}, {121, 2, 11, 7, 0, 0, 0, ""}, {121, 2, 2, 1, 0, 0, 0, ""},
    {121, 2, 3, 0, 0, 0, 0, ""}, {122, 2, 1, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {121, 2, 5, 0, 0, 0, 0, ""}, {118, 2, 1, 3, -1, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {118, 2, 3, 2, 1, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {118, 1, 0, 0, 2, 0, 0, ""},
    {123, 1, 0, 0, 0, 0, 0, ""}, {126, 2, 1, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {120, 2, 1, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {127, 2, 2, 0, 0, 0, 0, ""},
    {120, 2, 0, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {110, -1, 0, 0, 0, 0, 0, "LW3"},
    {111, 3, 3, 1, 0, 0, 0, ""}, {123, 3, 0, 0, 0, 0, 0, ""}, {111, 3, 2, 0, 0, 0, 0, ""},
    {123, 3, 0, 0, 0, 0, 0, ""}, {116, 3, 2, 0, 0, 0, 0, "nn"}, {116, 3, 3, 1, 0, 0, 0, "mm"},
    {123, 3, 0, 0, 0, 0, 0, ""}, {121, 3, 15, 0, 0, 0, 0, ""}, {123, 3, 0, 0, 0, 0, 0, ""},
    {121, 3, 4, 0, 0, 0, 0, ""}, {123, 3, 0, 0, 0, 0, 0, ""}, {54, 3, 0, 0, 0, 0, 0, ""}, {54, 2, 0, 0, 0, 0, 0, ""},
    {54, 1, 0, 0, 0, 0, 0, ""},
};

static const Step appscript[] = {
    {0, -1, 0, 0, 0, 0, 0, "Owner"}, {100, -1, 512, 512, 0, 0, 0, ""}, {100, -1, 64, 32, 0, 0, 0, ""},
    {101, -1, 0, 0, 0, 0, 0, ""}, {101, -1, 1, 0, 0, 0, 0, ""}, {101, -1, 2, 0, 0, 0, 0, ""},
    {103, 2, 0, 1, 0, 0, 0, ""}, {102, 2, 9, 0, 0, 0, 0, "dot.png"}, {103, 2, 7, 2, 2, 2, 2, ""},
    {130, -1, 0, 0, 0, 0, 0, ""}, {130, -1, 1, 0, 0, 0, 0, ""}, {133, 0, 0, 0, 0, 0, 0, ""},
    {133, 1, 0, 0, 0, 0, 0, ""}, {134, 0, 40, 0, 0, 0, 0, ""}, {134, 0, 400, 0, 0, 0, 0, ""},
    {134, 0, 136, 0, 0, 0, 0, ""}, {134, 0, 136, 5, 0, 0, 0, ""}, {134, 0, 3, 0, 1, 0, 0, ""},
    {134, 0, 136, 5, 0, 0, 0, ""}, {134, 0, 3, 5, 1, 0, 0, ""}, {134, 0, 136, 5, 0, 0, 0, ""},
    {131, 0, 0, 0, 0, 0, 0, "skin.png"}, {133, 0, 0, 0, 0, 0, 0, ""}, {132, 0, 0, 0, 0, 0, 0, ""},
    {133, 0, 0, 0, 0, 0, 0, ""}, {133, 0, 0, 0, 0, 0, 0, ""}, {132, 0, 1, 0, 0, 0, 0, ""},
    {131, 0, 0, 0, 0, 0, 0, "other.png"}, {133, 0, 0, 0, 0, 0, 0, ""}, {134, 0, 5, 0, 0, 0, 0, ""},
    {133, 0, 0, 0, 0, 0, 0, ""}, {131, 1, 0, 0, 0, 0, 0, "b.png"}, {135, 1, 0, 0, 0, 0, 0, ""},
    {135, 0, 0, 0, 0, 0, 0, ""},
};

static std::string RunWith(const Step *steps, size_t count, void (*op)(int, int, int, int, int, int, int, const char *))
{
    out.clear();
    app = new TestAppearance();
    app->m_pCreator = nullptr;
    void *memory = calloc(1, sizeof(Desktop));
    desk = (Desktop *)memory;
    new (&desk->m_SystemAreas) Array<Widget *>();
    new (&desk->m_CaptureBlocks) Array<CIndexedCaptureBlock>();
    new (&desk->m_ModalWidgets) Array<Widget *>();
    new (&desk->m_TouchCoords) Array<int>();
    new (&desk->m_ContextMenus) Array<Widget *>();
    new (&desk->m_PrerenderQueue) Array<Widget *>();
    new (&desk->m_PrerenderContexts) Array<System::Rendering::RenderContext *>();
    new (&desk->m_PrerenderImages) Array<System::Importers::ImageData *>();
    new (&desk->m_PrerenderedWidgets) Array<Widget *>();
    desk->m_pAppearance = app;
    desk->m_Layout.right = 480;
    desk->m_Layout.bottom = 320;
    Desktop *previous = Desktop::m_pInstance;
    Desktop::m_pInstance = desk;
    for (size_t i = 0; i < count; i++)
        op(steps[i].op, steps[i].a, steps[i].b, steps[i].c, steps[i].d, steps[i].e, steps[i].f, steps[i].s);
    std::string summary = out;
    logging = false;
    for (size_t n = 0; n < items.size(); n++)
        if (items[n] != nullptr && items[n]->m_pParent == nullptr)
            delete items[n];
    for (size_t n = 0; n < layers.size(); n++)
        if (n < 6 && !added[n])
            delete layers[n];
    for (Layers::Layer *layer : kept)
        delete layer;
    for (Appearance *ap : apps)
        delete ap;
    apps.clear();
    for (MomongaSprite *m : sprs) {
        delete[] m->m_pModuleX; delete[] m->m_pModuleY; delete[] m->m_pModuleWidth; delete[] m->m_pModuleHeight; delete[] m->m_ppModuleNames;
        delete[] m->m_pFrameWidth; delete[] m->m_pFrameHeight; delete[] m->m_pFramePosX; delete[] m->m_pFramePosY; delete[] m->m_ppFrameNames;
        for (int i = 0; i < m->m_nAnims; i++) { delete[] m->m_ppAnimFrames[i]; delete[] m->m_ppAnimFrameX[i]; delete[] m->m_ppAnimFrameY[i]; }
        delete[] m->m_pAnimLength; delete[] m->m_ppAnimFrames; delete[] m->m_ppAnimFrameX; delete[] m->m_ppAnimFrameY; delete[] m->m_ppAnimNames;
        m->m_nModules = 0; m->m_nFrames = 0; m->m_nAnims = 0;
        m->m_pModuleX = m->m_pModuleY = m->m_pModuleWidth = m->m_pModuleHeight = nullptr; m->m_ppModuleNames = nullptr;
        m->m_pFrameWidth = m->m_pFrameHeight = m->m_pFramePosX = m->m_pFramePosY = nullptr; m->m_ppFrameNames = nullptr;
        m->m_pAnimLength = nullptr; m->m_ppAnimFrames = m->m_ppAnimFrameX = m->m_ppAnimFrameY = nullptr; m->m_ppAnimNames = nullptr;
        m->m_pImage = nullptr;
        delete m;
    }
    for (System::Importers::ImageData *image : imgs)
        free(image);
    items.clear(); idx.clear(); layers.clear(); added.clear(); kept.clear(); held = nullptr;
    imgs.clear(); iidx.clear(); sprs.clear(); sidx.clear();
    desk->m_SystemAreas.~Array<Widget *>();
    desk->m_CaptureBlocks.~Array<CIndexedCaptureBlock>();
    desk->m_ModalWidgets.~Array<Widget *>();
    desk->m_TouchCoords.~Array<int>();
    desk->m_ContextMenus.~Array<Widget *>();
    desk->m_PrerenderQueue.~Array<Widget *>();
    desk->m_PrerenderContexts.~Array<System::Rendering::RenderContext *>();
    desk->m_PrerenderImages.~Array<System::Importers::ImageData *>();
    desk->m_PrerenderedWidgets.~Array<Widget *>();
    Desktop::m_pInstance = previous;
    free(memory);
    delete app;
    logging = true;
    return summary;
}

static std::string Run(const Step *steps, size_t count)
{
    return RunWith(steps, count, Op);
}

static std::string Summary()
{
    return Run(script, sizeof(script) / sizeof(script[0]));
}

// the appearance's colours, fonts and the layers it cuts from its skin
static std::string AppearanceSummary()
{
    return Run(appscript, sizeof(appscript) / sizeof(appscript[0]));
}

}
