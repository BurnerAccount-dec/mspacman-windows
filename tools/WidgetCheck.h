// apktest: a scripted run of widgets (Widget, ElasticScroller, DynamicLayout, GradientFill, Layer and the desktop's
// focus): layouts, client areas, scrolling, dynamic layouts, touches, focus and properties, on a stand-in desktop and
// appearance. Test widgets and layers log the calls the library makes to them; the summary matches the one the game's
// own code gives for the same script. Painting is left out: it needs a renderer, and is compared elsewhere.
#pragma once
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/DynamicLayout.h"
#include "NamcoWorks/Grin/Effects/GradientFill.h"
#include "NamcoWorks/Grin/Layers/Layer.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <new>
#include <string>
#include <vector>

namespace WidgetCheck {

using namespace NamcoWorks;
using namespace NamcoWorks::Grin;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::StringUTF8;

static std::string out;
static bool logging = true;
static void L(const char *f, ...) { if (!logging) return; char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); out += b; out += '\n'; }
static std::map<Container *, int> idx;
static std::vector<Widget *> items;
static std::vector<Layers::Layer *> layers;
static int I(const void *c) { if (!c) return -1; auto it = idx.find((Container *)c); return it == idx.end() ? -2 : it->second; }
static unsigned B(float f) { unsigned u; memcpy(&u, &f, 4); return u; }

struct TW : Widget {
    TW(const char *n) : Widget(n) {}
    ~TW() override { L("D %d", I(this)); auto it = idx.find(this); if (it != idx.end()) { items[it->second] = nullptr; idx.erase(it); } }
    void OnPaint(Renderer *r, Appearance *a) override { L("P %d", I(this)); Widget::OnPaint(r, a); }
    bool OnTouch(TouchOutputEvent *e) override { L("T %d %d %d %d %d %d", I(this), e->m_iX, e->m_iY, e->m_iLastX, e->m_iLastY, e->m_eType); return Widget::OnTouch(e); }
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

struct TL : Layers::Layer {
    void UpdateSize() override { L("LUS"); }
    void UpdateSpecific(long long t) override { L("LUP %lld", t); }
    void PaintSpecific(Renderer *, const int &x, const int &y, const int &w, const int &h) override { L("LPS %d %d %d %d", x, y, w, h); }
};

static TestAppearance *app;
static Desktop *desk;

static void dumpw(int n, Widget *w)
{
    char b[1600]; int k = 0;
    auto R4 = [&](const nwRectT<int> &r) { k += snprintf(b + k, sizeof b - k, " %d,%d,%d,%d", r.left, r.top, r.right, r.bottom); };
    k += snprintf(b + k, sizeof b - k, "W %d par=%d own=%d", n, I(w->m_pParent), I(w->m_pOwner));
    R4(w->m_Layout); R4(w->m_ClientOffsets); R4(w->m_LastSize);
    k += snprintf(b + k, sizeof b - k, " min=%d,%d pos=%d,%d,%d,%d v=%d en=%d modal=%d bits=%02x cc=%d fs=%d ls=%d cid=%s pn=%s app=%d",
                  w->m_iMinWidth, w->m_iMinHeight, w->m_iPositionX.m_iValue, w->m_iPositionY.m_iValue, w->m_iPositionWidth.m_iValue,
                  w->m_iPositionHeight.m_iValue, w->m_bVisible, w->m_bEnabled.m_iValue, w->m_bModal, w->m_Bits.m_Bytes[0], w->m_bCaptionChanged,
                  w->m_iFontSize.m_iValue, w->m_iFontLetterSpacing.m_iValue, w->m_sCaptionId.m_sValue.c_str(), w->m_sParentName.m_sValue.c_str(),
                  w->m_pAppearance == app ? 1 : (w->m_pAppearance ? 2 : 0));
    ElasticScroller *s = w->m_pScroller;
    k += snprintf(b + k, sizeof b - k, " S %08x %08x %08x %08x %08x %08x %08x %08x st=%d,%d o=%d,%d start=%d,%d f=%d sp=%08x,%08x el=%d,%d t=%lld",
                  B(s->m_fAreaLeft), B(s->m_fAreaTop), B(s->m_fAreaRight), B(s->m_fAreaBottom), B(s->m_fLeft), B(s->m_fTop), B(s->m_fRight), B(s->m_fBottom),
                  s->m_eStateX, s->m_eStateY, s->m_bOutsideX, s->m_bOutsideY, s->m_iStartX, s->m_iStartY, s->m_bFollowPosition, B(s->m_fSpeedX), B(s->m_fSpeedY),
                  s->m_iElasticityX, s->m_iElasticityY, s->m_nScrollBarTime);
    DynamicLayout *d = (DynamicLayout *)w->m_pDynamicLayout.m_pObject;
    if (d) {
        k += snprintf(b + k, sizeof b - k, " DL %d,%d,%d,%d up=%d rd=%d dirty=%d a=%x d=%x u=%d,%d,%d b=%d,%d,%d,%d",
                      d->m_AttachedLayout.left, d->m_AttachedLayout.top, d->m_AttachedLayout.right, d->m_AttachedLayout.bottom, d->m_bUpdating.m_iValue,
                      d->m_bReadLayout.m_iValue, d->m_bDirty.m_iValue, d->m_nAnchor.m_iValue, d->m_nDock.m_iValue, d->m_eBorderUnitType.m_iValue,
                      d->m_eSizeUnitType.m_iValue, d->m_eSizeUnitReferenceSide.m_iValue, d->m_nBorderLeft.m_iValue, d->m_nBorderRight.m_iValue,
                      d->m_nBorderTop.m_iValue, d->m_nBorderBottom.m_iValue);
    }
    k += snprintf(b + k, sizeof b - k, " rh=%d", w->m_OnResize.m_Handlers.m_nCount);
    L("%s", b);
}

static void Op(int op, int a, int b, int c, int d, int e, int f, const char *s)
{
    Widget *A = a >= 0 && a < (int)items.size() ? items[a] : nullptr;
    Widget *Bw = b >= 0 && b < (int)items.size() ? items[b] : nullptr;
    switch (op) {
    case 0: { TW *w = new TW(s); int n = (int)items.size(); items.push_back(w); idx[w] = n; L("N %d", n); break; }
    case 1: A->SetParent(Bw); break;
    case 2: A->SetOwner(Bw); break;
    case 3: A->SetPosition(b, c); break;
    case 4: A->SetSize(b, c); break;
    case 5: A->SetLayout(nwRectT<int>(b, c, d, e)); break;
    case 6: A->SetLayout(b, c, d, e); break;
    case 7: A->SetClientOffsets(b, c, d, e); break;
    case 8: A->SetClientSize(b, c); break;
    case 9: A->SetMinimumSize(b, c); break;
    case 10: A->FitToParent(); break;
    case 11: A->AutosizeToChildren(); break;
    case 12: { nwRectT<int> r = A->GetLayout(Bw); L("R %d %d %d %d", r.left, r.top, r.right, r.bottom); break; }
    case 13: { nwRectT<int> r = A->GetClientRect(); L("R %d %d %d %d", r.left, r.top, r.right, r.bottom); break; }
    case 14: { nwRectT<int> r = A->GetAbsoluteLayout(); L("R %d %d %d %d", r.left, r.top, r.right, r.bottom); break; }
    case 15: { nwRectT<int> r = A->GetAbsoluteClientLayout(); L("R %d %d %d %d", r.left, r.top, r.right, r.bottom); break; }
    case 16: { int x = b, y = c; A->GetAbsolutePosition(x, y); L("P2 %d %d", x, y); break; }
    case 17: L("B %d", A->IsClippedY(b)); break;
    case 18: { nwRectT<int> r(9, 9, 9, 9); A->ComputeSize(r); L("R %d %d %d %d", r.left, r.top, r.right, r.bottom); break; }
    case 19: L("B %d", A->PerformHitTest(b, c)); break;
    case 20: { nwRectT<int> r; r.left = b; r.top = c; r.right = d; r.bottom = e; L("B %d", A->PerformHitTest(r)); break; }
    case 21: L("Zl %d", A->GetZLevel()); break;
    case 22: A->Show(b != 0); break;
    case 23: A->Hide(); break;
    case 24: A->Enable(b != 0); break;
    case 25: A->m_bCanReceiveFocus = b != 0; A->SetFocus(); L("F %d", I(desk->m_pFocus)); break;
    case 26: L("B %d", A->HasFocus()); break;
    case 28: A->SetCaption(StringUTF8(s)); break;
    case 29: A->SetCaptionId(NamcoWorksApi::Types::String(s)); break;
    case 30: { System::Reflection::nw_property *p[] = {&A->m_iPositionX, &A->m_iPositionY, &A->m_iPositionWidth, &A->m_iPositionHeight, &A->m_sCaption, &A->m_iSystemFontIndex};
               p[b]->FromString(s); break; }
    case 31: A->SetScrollElasticity(b, c); break;
    case 32: A->ScrollManual((float)b / 4.0f, (float)c / 4.0f, d != 0); break;
    case 33: A->ScrollInertial((float)b / 4.0f, (float)c / 4.0f); break;
    case 34: A->ScrollBounceBack(); break;
    case 35: A->ScrollToTarget((float)b, (float)c, (float)d / 4.0f, (float)e / 4.0f); break;
    case 36: L("B %d", A->ScrollToTarget((float)b, (float)c, (float)d / 4.0f, (float)e / 4.0f, (float)f, (float)f / 2.0f)); break;
    case 37: A->StopScrolling(); break;
    case 38: L("U %d", A->Update(b)); break;
    case 39: L("S %d %d %d %d %d %d", A->IsScrolling(), A->IsScrollable((ScrollDirection_t)1), A->IsScrollable((ScrollDirection_t)2), A->IsScrollable((ScrollDirection_t)3), A->GetScrollOffsetX(), A->GetScrollOffsetY()); break;
    case 40: A->SetScrollOffset(b, c); break;
    case 41: A->CreateDynamicLayout(); break;
    case 42: A->GetDynamicLayout(false)->SetDock(b); break;
    case 43: A->GetDynamicLayout(false)->SetAnchor(b); break;
    case 44: A->GetDynamicLayout(false)->SetBorder(b, c); break;
    case 45: A->GetDynamicLayout(false)->SetBorderUnitType(b); break;
    case 46: A->GetDynamicLayout(false)->SetSizeUnitType(b); A->GetDynamicLayout(false)->SetSizeUnitReferenceSide(c); break;
    case 47: A->ApplyDynamicLayout(); break;
    case 48: L("G %s", A->GetDynamicLayout(false)->GetDescription().c_str()); break;
    case 49: A->DestroyDynamicLayout(); break;
    case 50: { TouchOutputEvent ev; ev.m_iX = (short)b; ev.m_iY = (short)c; ev.m_iLastX = (short)d; ev.m_iLastY = (short)e; ev.m_eType = (short)f;
               bool r = A->DoTouchEvent(&ev); L("TE %d %d %d %d %d", r, ev.m_iX, ev.m_iY, ev.m_iLastX, ev.m_iLastY); break; }
    case 51: A->m_Bits.m_Bytes[0] = (unsigned char)b; break;
    case 53: { Effects::GradientFill *g = new Effects::GradientFill(); unsigned int cs[4] = {(unsigned)b, (unsigned)c, (unsigned)d, (unsigned)e};
               Color *slots[4] = {&g->m_cTopLeftColor.m_Value, &g->m_cTopRightColor.m_Value, &g->m_cBottomRightColor.m_Value, &g->m_cBottomLeftColor.m_Value};
               for (int i = 0; i < 4; i++) memcpy((void *)slots[i], &cs[i], 4);
               g->OnPropertyChanged(nullptr); A->m_pFillMode.m_pObject = g; break; }
    case 54: delete A; break;
    case 55: for (size_t n = 0; n < items.size(); n++) if (items[n]) dumpw((int)n, items[n]);
             L("DESK focus=%d cap=%d", I(desk->m_pFocus), I(desk->m_pCapture)); break;
    case 56: { unsigned int cc = (unsigned)b; Color col; memcpy((void *)&col, &cc, 4); A->SetBkgColor(col); A->m_bPaintBackground = c != 0;
               unsigned int mc = (unsigned)d; Color m; memcpy((void *)&m, &mc, 4); A->SetColor(m); break; }
    case 57: A->m_pScroller->m_nScrollBarTime = d; break;
    case 58: A->SetAppearance(b ? app : nullptr); L("A %d", A->GetAppearance() == app); break;
    case 59: L("C %s", A->GetDescription().c_str()); break;
    case 70: { TL *l = new TL(); layers.push_back(l); L("NL %d", (int)layers.size() - 1); break; }
    case 71: { Layers::Layer *l = layers[a]; switch (b) {
        case 0: l->SetLayout(c, d, e, f); break;
        case 1: { nwRectT<int> r; r.left = c; r.top = d; r.right = e; r.bottom = f; l->SetLayout(r); break; }
        case 2: l->SetPos(c, d); break;
        case 3: l->SetSize(c, d); break;
        case 4: l->SetOwner(items[c]); break;
        case 5: l->SetLayout((System::Reflection::nwObject *)items[c]); break;
        case 6: l->SetLayoutAngle((float)c / 8.0f); break;
        case 7: { unsigned int cc = (unsigned)c; Color col; memcpy((void *)&col, &cc, 4); l->SetColor(col); break; }
        case 8: l->SetBlendingMode(c); break;
        case 9: l->SetVisible(c != 0); break;
        case 10: l->EnableUpdate(c != 0); break;
        case 11: l->OnUpdate(c); break;
        case 12: l->CreateDynamicLayout(); break;
        case 13: l->GetDynamicLayout(false)->SetDock(c); break;
        case 14: l->GetDynamicLayout(false)->SetAnchor(c); l->GetDynamicLayout(false)->SetBorder(0x50005, d); break;
        case 15: l->ApplyDynamicLayout(); break;
        case 16: { System::Reflection::nw_property *p[] = {&l->m_iPositionX, &l->m_iPositionY, &l->m_iPositionWidth, &l->m_iPositionHeight}; p[c]->FromString(s); break; }
        case 18: { nwRectT<int> r = l->GetLayout(); L("LR %d %d %d %d %d %d %d %d", r.left, r.top, r.right, r.bottom, l->GetPosX(), l->GetPosY(), l->GetWidth(), l->GetHeight());
                   DynamicLayout *d = (DynamicLayout *)l->m_pDynamicLayout.m_pObject;
                   if (d) L("LDL %d,%d,%d,%d dirty=%d", d->m_AttachedLayout.left, d->m_AttachedLayout.top, d->m_AttachedLayout.right, d->m_AttachedLayout.bottom, d->m_bDirty.m_iValue);
                   unsigned int color; memcpy(&color, &l->m_color.m_Value, 4);
                   L("LS %d %d %d %d %08x %s ow=%d", l->m_bVisible, l->m_bUpdate, l->m_ePaintBlending.m_iValue, l->GetClientAreaPaint(), color, l->GetName().c_str(), I(l->GetOwner()));
                   break; }
        case 19: l->DestroyDynamicLayout(); break;
        case 20: delete l; layers[a] = nullptr; break;
        } break; }
    }
}


struct Step { int op, a, b, c, d, e, f; const char *s; };
static const Step script[] = {
    {0, -1, 0, 0, 0, 0, 0, "Root"}, {0, -1, 0, 0, 0, 0, 0, "Panel"}, {0, -1, 0, 0, 0, 0, 0, "Button A"},
    {0, -1, 0, 0, 0, 0, 0, "Button B"}, {0, -1, 0, 0, 0, 0, 0, "Owned"}, {55, -1, 0, 0, 0, 0, 0, ""},
    {58, 0, 1, 0, 0, 0, 0, ""}, {6, 0, 0, 0, 480, 320, 0, ""}, {1, 1, 0, 0, 0, 0, 0, ""},
    {5, 1, 10, 20, 300, 200, 0, ""}, {7, 1, 5, 6, 7, 8, 0, ""}, {1, 2, 1, 0, 0, 0, 0, ""},
    {6, 2, 15, 25, 100, 40, 0, ""}, {1, 3, 1, 0, 0, 0, 0, ""}, {6, 3, 15, 80, 120, 50, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {12, 2, -1, 0, 0, 0, 0, ""}, {12, 2, 0, 0, 0, 0, 0, ""}, {12, 3, 2, 0, 0, 0, 0, ""},
    {13, 1, 0, 0, 0, 0, 0, ""}, {14, 2, 0, 0, 0, 0, 0, ""}, {14, 4, 0, 0, 0, 0, 0, ""}, {15, 2, 0, 0, 0, 0, 0, ""},
    {16, 3, 1, 2, 0, 0, 0, ""}, {17, 2, -1, 0, 0, 0, 0, ""}, {17, 2, 10, 0, 0, 0, 0, ""},
    {17, 2, 500, 0, 0, 0, 0, ""}, {17, 0, 10, 0, 0, 0, 0, ""}, {18, 1, 0, 0, 0, 0, 0, ""},
    {18, 2, 0, 0, 0, 0, 0, ""}, {19, 2, 15, 25, 0, 0, 0, ""}, {19, 2, 116, 66, 0, 0, 0, ""},
    {19, 2, 117, 66, 0, 0, 0, ""}, {20, 2, 0, 0, 16, 26, 0, ""}, {20, 2, 200, 200, 300, 300, 0, ""},
    {21, 3, 0, 0, 0, 0, 0, ""}, {21, 0, 0, 0, 0, 0, 0, ""}, {9, 2, 50, 50, 0, 0, 0, ""}, {4, 2, 10, 10, 0, 0, 0, ""},
    {4, 2, -5, 60, 0, 0, 0, ""}, {8, 1, 100, 100, 0, 0, 0, ""}, {10, 3, 0, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {11, 1, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {22, 2, 0, 0, 0, 0, 0, ""},
    {25, 3, 1, 0, 0, 0, 0, ""}, {26, 3, 0, 0, 0, 0, 0, ""}, {25, 2, 0, 0, 0, 0, 0, ""}, {23, 3, 0, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {25, 3, 1, 0, 0, 0, 0, ""}, {24, 3, 0, 0, 0, 0, 0, ""}, {24, 3, 1, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {24, 3, 0, 0, 0, 0, 0, ""}, {25, 3, 1, 0, 0, 0, 0, ""}, {24, 3, 1, 0, 0, 0, 0, ""},
    {26, 3, 0, 0, 0, 0, 0, ""}, {28, 2, 0, 0, 0, 0, 0, "Play"}, {29, 2, 0, 0, 0, 0, 0, "START_GAME"},
    {30, 2, 4, 0, 0, 0, 0, "Again"}, {30, 2, 0, 0, 0, 0, 0, "33"}, {30, 2, 2, 0, 0, 0, 0, "77"},
    {30, 2, 5, 0, 0, 0, 0, "2"}, {59, 2, 0, 0, 0, 0, 0, ""}, {59, 0, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {39, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 20, 300, 600, 0, ""}, {39, 1, 0, 0, 0, 0, 0, ""},
    {31, 1, 30, 30, 0, 0, 0, ""}, {32, 1, 0, -40, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {32, 1, 0, 400, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {32, 1, 0, -2000, 1, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {34, 1, 0, 0, 0, 0, 0, ""}, {38, 1, 16, 0, 0, 0, 0, ""},
    {38, 1, 16, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {33, 1, 0, -80, 0, 0, 0, ""},
    {38, 1, 16, 0, 0, 0, 0, ""}, {38, 1, 16, 0, 0, 0, 0, ""}, {38, 1, 16, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {37, 1, 0, 0, 0, 0, 0, ""}, {40, 1, 5, 7, 0, 0, 0, ""}, {39, 1, 0, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {35, 1, 0, 50, 0, 20, 0, ""}, {38, 1, 16, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {36, 1, 0, 30, 0, 12, 10, ""}, {38, 1, 16, 0, 0, 0, 0, ""},
    {38, 1, 16, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {36, 1, -1, 30, 0, 12, 10, ""},
    {37, 1, 0, 0, 0, 0, 0, ""}, {31, 1, 0, 0, 0, 0, 0, ""}, {32, 1, 0, 100, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {41, 2, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {42, 2, 327685, 0, 0, 0, 0, ""}, {47, 2, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {42, 2, 0, 0, 0, 0, 0, ""}, {43, 2, 131074, 0, 0, 0, 0, ""}, {47, 2, 0, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {43, 2, 262148, 0, 0, 0, 0, ""}, {44, 2, 327685, 10, 0, 0, 0, ""},
    {47, 2, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {45, 2, 1, 0, 0, 0, 0, ""}, {47, 2, 0, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {46, 2, 1, 3, 0, 0, 0, ""}, {47, 2, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {42, 2, 4, 0, 0, 0, 0, ""}, {47, 2, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {42, 2, 262144, 0, 0, 0, 0, ""}, {47, 2, 0, 0, 0, 0, 0, ""}, {48, 2, 0, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {4, 1, 280, 300, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {38, 1, 16, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {49, 2, 0, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {51, 3, 5, 0, 0, 0, 0, ""}, {50, 0, 40, 120, 40, 120, 0, ""},
    {50, 0, 45, 125, 40, 120, 2, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {50, 0, 500, 500, 500, 500, 0, ""},
    {50, 0, 40, 120, 40, 120, 11, ""}, {50, 0, 40, 130, 40, 120, 12, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {51, 3, 0, 0, 0, 0, 0, ""}, {50, 0, 30, 110, 30, 110, 0, ""}, {50, 0, 30, 110, 25, 100, 2, ""},
    {56, 2, (int)0x80402010, 1, (int)0x80ffffff, 0, 0, ""},
    {53, 3, (int)0xffffffff, 16711935, (int)0xffffffff, (int)0xffffffff, 0, ""}, {51, 2, 8, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {57, 1, 1, 9, 1000, 0, 0, ""}, {22, 4, 0, 0, 0, 0, 0, ""},
    {54, 2, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {54, 0, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {0, -1, 0, 0, 0, 0, 0, "Owner"}, {58, 5, 1, 0, 0, 0, 0, ""}, {6, 5, 10, 20, 200, 100, 0, ""},
    {70, -1, 0, 0, 0, 0, 0, ""}, {71, 0, 18, 0, 0, 0, 0, ""}, {71, 0, 4, 5, 0, 0, 0, ""},
    {71, 0, 18, 0, 0, 0, 0, ""}, {71, 0, 0, 5, 6, 30, 40, ""}, {71, 0, 18, 0, 0, 0, 0, ""},
    {71, 0, 2, -7, 9, 0, 0, ""}, {71, 0, 3, 50, 60, 0, 0, ""}, {71, 0, 18, 0, 0, 0, 0, ""},
    {71, 0, 1, 1, 2, 30, 50, ""}, {71, 0, 18, 0, 0, 0, 0, ""}, {71, 0, 5, 5, 0, 0, 0, ""},
    {71, 0, 18, 0, 0, 0, 0, ""}, {71, 0, 16, 0, 0, 0, 0, "12"}, {71, 0, 16, 3, 0, 0, 0, "25"},
    {71, 0, 18, 0, 0, 0, 0, ""}, {71, 0, 6, 12, 0, 0, 0, ""}, {71, 0, 7, (int)0x80ff4020, 0, 0, 0, ""},
    {71, 0, 8, 3, 0, 0, 0, ""}, {71, 0, 9, 0, 0, 0, 0, ""}, {71, 0, 9, 1, 0, 0, 0, ""}, {71, 0, 8, 2, 0, 0, 0, ""},
    {71, 0, 11, 16, 0, 0, 0, ""}, {71, 0, 10, 0, 0, 0, 0, ""}, {71, 0, 11, 16, 0, 0, 0, ""},
    {71, 0, 18, 0, 0, 0, 0, ""}, {71, 0, 12, 0, 0, 0, 0, ""}, {71, 0, 18, 0, 0, 0, 0, ""},
    {71, 0, 13, 327685, 0, 0, 0, ""}, {71, 0, 15, 0, 0, 0, 0, ""}, {71, 0, 18, 0, 0, 0, 0, ""},
    {71, 0, 13, 0, 0, 0, 0, ""}, {71, 0, 14, 131074, 5, 0, 0, ""}, {71, 0, 15, 0, 0, 0, 0, ""},
    {71, 0, 18, 0, 0, 0, 0, ""}, {71, 0, 3, 20, 20, 0, 0, ""}, {71, 0, 15, 0, 0, 0, 0, ""},
    {71, 0, 18, 0, 0, 0, 0, ""}, {71, 0, 19, 0, 0, 0, 0, ""}, {71, 0, 18, 0, 0, 0, 0, ""},
    {70, -1, 0, 0, 0, 0, 0, ""}, {71, 1, 4, 5, 0, 0, 0, ""}, {71, 1, 18, 0, 0, 0, 0, ""},
    {71, 1, 20, 0, 0, 0, 0, ""}, {71, 0, 20, 0, 0, 0, 0, ""},
};

// The desktop's members are made valid one by one (the desktop itself cannot be made yet); the items left are deleted
// afterwards
static std::string Summary()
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
    for (const Step &step : script)
        Op(step.op, step.a, step.b, step.c, step.d, step.e, step.f, step.s);
    std::string summary = out;
    logging = false;
    for (size_t n = 0; n < items.size(); n++)
        if (items[n] != nullptr && items[n]->m_pParent == nullptr)
            delete items[n];
    for (Layers::Layer *layer : layers)
        delete layer;
    items.clear();
    idx.clear();
    layers.clear();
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
    return summary;
}

}
