// apktest: a scripted run of the standard widgets (Window, Button, Static, Frame, SizeWidget) and KeyBinding: their
// construction (colours, sizes, states and layers), a window's buttons, centring, closing, activation and place in
// front, a button's presses, releases and states, the events they broadcast, and their deletion, on the stand-in
// desktop and appearance of the layers check. The summary matches the one the game's own code gives for the same
// script. Painting is left out, and so are the move and resize handles (the game updates an owned handle through a
// widget it does not have).
#pragma once
#include "LayersCheck.h"
#include "NamcoWorks/Grin/KeyBinding.h"
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/Grin/Standard/Button.h"
#include "NamcoWorks/Grin/Standard/Frame.h"
#include "NamcoWorks/Grin/Standard/SizeWidget.h"
#include "NamcoWorks/Grin/Standard/Static.h"
#include "NamcoWorks/Grin/Standard/Window.h"
#include "NamcoWorks/System/Events/EventDispatcher.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"

namespace StandardCheck {

using namespace LayersCheck;
using System::Kernel::Root;

static void forget(Widget *w) { L("D %d", I(w)); auto it = idx.find(w); if (it != idx.end()) { items[it->second] = nullptr; idx.erase(it); } }

// Each logs its deletion and the widget's resizes (the window's parent resize does not reach the widget's)
struct XWindow : Standard::Window {
    XWindow(const char *n) : Window(n) {}
    ~XWindow() override { forget(this); }
    void OnResize() override { L("Z %d", I(this)); Window::OnResize(); }
};
struct XButton : Standard::Button {
    XButton(const char *n) : Button(n) {}
    XButton(bool b) : Button(b) {}
    ~XButton() override { forget(this); }
    void OnResize() override { L("Z %d", I(this)); Button::OnResize(); }
    void OnParentResized() override { L("Q %d", I(this)); Button::OnParentResized(); }
};
struct XStatic : Standard::Static {
    XStatic(const char *n) : Static(n) {}
    XStatic(bool b) : Static(b) {}
    ~XStatic() override { forget(this); }
    void OnResize() override { L("Z %d", I(this)); Static::OnResize(); }
    void OnParentResized() override { L("Q %d", I(this)); Static::OnParentResized(); }
};
struct XFrame : Standard::Frame {
    XFrame(const char *n) : Frame(n) {}
    ~XFrame() override { forget(this); }
    void OnResize() override { L("Z %d", I(this)); Frame::OnResize(); }
    void OnParentResized() override { L("Q %d", I(this)); Frame::OnParentResized(); }
};
struct XSize : Standard::SizeWidget {
    XSize(const char *n) : SizeWidget(n) {}
    ~XSize() override { forget(this); }
    void OnResize() override { L("Z %d", I(this)); SizeWidget::OnResize(); }
    void OnParentResized() override { L("Q %d", I(this)); SizeWidget::OnParentResized(); }
};

static int reg(Widget *w) { auto it = idx.find(w); if (it != idx.end()) return it->second; int n = (int)items.size(); items.push_back(w); idx[w] = n; return n; }
static int IX(Widget *w) { if (!w) return -1; return reg(w); }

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

static void dumpstd(int n, Widget *w)
{
    if (w->IsKindOf(Standard::Window::CD)) {
        Standard::Window *x = (Standard::Window *)w;
        int rs = IX((Widget *)x->m_pResizeWidget);
        int mv = IX((Widget *)x->m_pMoveWidget);
        L("SW %d hide=%d,%d,%d,%d menu=%d,%d,%d,%d c=%d rs=%d mv=%d th=%d bits=%02x%02x front=%d", n, x->m_HideButton.left, x->m_HideButton.top,
          x->m_HideButton.right, x->m_HideButton.bottom, x->m_MenuButton.left, x->m_MenuButton.top, x->m_MenuButton.right, x->m_MenuButton.bottom,
          x->m_bCentered, rs, mv, x->m_iTitleHeight, x->m_Bits.m_Bytes[0], x->m_Bits.m_Bytes[1], x->IsFrontWindow());
    } else if (w->IsKindOf(Standard::Button::CD)) {
        Standard::Button *x = (Standard::Button *)w;
        L("SB %d tx=%08x bk=%08x sh=%d pr=%d act=%d key=%d,%d %s", n, C4(*x->GetTxtColor()), C4(*x->GetBkgColor()), x->m_bShowShadow, x->m_bPressed,
          (int)x->m_eDefaultAction, x->m_pShortcut->m_iKey, x->m_pShortcut->m_iModifier, x->m_pShortcut->ToString().c_str());
    } else if (w->IsKindOf(Standard::Static::CD)) {
        Standard::Static *x = (Standard::Static *)w;
        L("SS %d as=%d ang=%08x", n, x->m_bAutoSize.m_iValue, B(x->m_nAngle.m_fValue));
    } else if (w->IsKindOf(Standard::SizeWidget::CD)) {
        L("SZ %d st=%d cur=%d", n, w->GetStyle(), w->m_iCursor);
    }
    L("C %d %s", n, w->GetDescription().c_str());
}

static TouchOutputEvent MK(int x, int y, int lx, int ly, int type)
{
    TouchOutputEvent e;
    e.m_iX = (short)x; e.m_iY = (short)y; e.m_iLastX = (short)lx; e.m_iLastY = (short)ly; e.m_eType = (short)type;
    return e;
}

static void Op(int op, int a, int b, int c, int d, int e, int f, const char *s)
{
    Widget *A = a >= 0 && a < (int)items.size() ? items[a] : nullptr;
    Widget *Bw = b >= 0 && b < (int)items.size() ? items[b] : nullptr;
    switch (op) {
    case 2: A->SetOwner(Bw); break;
    case 4: A->SetSize(b, c); break;
    case 22: A->Show(b != 0); break;
    case 24: A->Enable(b != 0); break;
    case 31: A->SetScrollElasticity(b, c); break;
    case 38: L("U %d", A->Update(b)); break;
    case 50: { TouchOutputEvent ev = MK(b, c, d, e, f); bool r = A->DoTouchEvent(&ev); L("TE %d %d %d %d %d", r, ev.m_iX, ev.m_iY, ev.m_iLastX, ev.m_iLastY); break; }
    case 51: A->m_Bits.m_Bytes[0] = (unsigned char)b; break;
    case 55: for (size_t n = 0; n < items.size(); n++) if (items[n]) dumpw((int)n, items[n]);
             L("DESK focus=%d cap=%d", I(desk->m_pFocus), I(desk->m_pCapture)); break;
    case 140: { Widget *w = nullptr;
        switch (b) { case 0: w = new XWindow(s); break; case 1: w = new XButton(s); break; case 2: w = new XStatic(s); break; case 3: w = new XFrame(s); break;
                     case 4: w = new XSize(s); break; case 5: w = new XStatic(c != 0); break; case 6: w = new XButton(c != 0); break; }
        L("N %d", reg(w)); break; }
    case 141: dumpstd(a, A); break;
    case 142: { Standard::Window *x = (Standard::Window *)A;
        switch (b) { case 0: x->Center(); break; case 1: L("FW %d", x->IsFrontWindow()); break; case 2: x->Close(c); break; case 3: x->Activate(); break;
                     case 4: x->OnParentResized(); break; case 5: x->InitWidgets(); break; case 7: x->OnBackButtonPressed(); break;
                     case 8: x->m_Bits.m_Bytes[0] = (unsigned char)c; x->m_Bits.m_Bytes[1] = (unsigned char)d; break; } break; }
    case 143: { Standard::Button *x = (Standard::Button *)A;
        switch (b) { case 0: x->trySwitchToState(c); break; case 1: x->OnEnabled(); break; case 2: x->SetPressed(c != 0); break; case 3: x->ShowShadow(c != 0); break;
                     case 4: x->SetDefaultAction((Standard::Button::ButtonAction_t)c); break; case 5: x->SetShortcut(c, d); break; case 6: x->DoDefaultAction(); break;
                     case 7: x->OnRelease(); break; case 8: x->NotifySwitchToState(c); break; case 9: L("PR %d", x->IsPressed()); break; } break; }
    case 144: { KeyBinding k(b, c); KeyBinding k2(k); L("KB %s %s %d", k.KeyToString(d).c_str(), k2.ToString().c_str(), k.Check()); break; }
    case 145: { System::Events::EventDispatcher *ev = Root::Events(); ev->Update();
        for (System::Events::GenericEvent *g = ev->GetFirstEvent(WidgetEvent::CD); g; g = ev->GetNextEvent(g, WidgetEvent::CD)) {
            long long p2 = (long long)g->m_pParam2; int rel = -9;
            for (size_t i = 0; i < items.size(); i++) if (items[i] && (long long)&items[i]->m_uidName == p2) rel = (int)i;
            L("EV %d %lld %d %lld", I(g->m_pSender), (long long)g->m_pParam1, rel, rel == -9 ? p2 : 0LL);
        } break; }
    case 147: desk->ShowModal(A, Bw); break;
    case 148: desk->SetCapture(A); break;
    case 149: L("UW %d", ((Standard::Window *)A)->Standard::Window::OnUpdate(b)); break;
    case 150: desk->SetActiveWindow(A); break;
    case 151: { TouchOutputEvent ev = MK(b, c, d, e, f); bool r = A->OnTouch(&ev); L("OT %d %d %d %d %d", r, ev.m_iX, ev.m_iY, ev.m_iLastX, ev.m_iLastY); break; }
    default: LayersCheck::Op(op, a, b, c, d, e, f, s); break;
    }
}

static const Step script[] = {
    {0, -1, 0, 0, 0, 0, 0, "Root"}, {58, 0, 1, 0, 0, 0, 0, ""}, {6, 0, 0, 0, 480, 320, 0, ""},
    {140, -1, 0, 0, 0, 0, 0, "Win"}, {141, 1, 0, 0, 0, 0, 0, ""}, {123, 1, 0, 0, 0, 0, 0, ""},
    {55, 0, 0, 0, 0, 0, 0, ""}, {140, -1, 1, 0, 0, 0, 0, "Btn"}, {141, 2, 0, 0, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {140, -1, 2, 0, 0, 0, 0, "Lbl"}, {141, 3, 0, 0, 0, 0, 0, ""},
    {123, 3, 0, 0, 0, 0, 0, ""}, {140, -1, 3, 0, 0, 0, 0, "Frm"}, {141, 4, 0, 0, 0, 0, 0, ""},
    {140, -1, 4, 0, 0, 0, 0, "Sz"}, {141, 5, 0, 0, 0, 0, 0, ""}, {140, -1, 5, 0, 0, 0, 0, ""},
    {141, 6, 0, 0, 0, 0, 0, ""}, {140, -1, 6, 1, 0, 0, 0, ""}, {141, 7, 0, 0, 0, 0, 0, ""},
    {140, -1, 6, 0, 0, 0, 0, ""}, {141, 8, 0, 0, 0, 0, 0, ""}, {123, 8, 0, 0, 0, 0, 0, ""},
    {55, 0, 0, 0, 0, 0, 0, ""}, {145, 0, 0, 0, 0, 0, 0, ""}, {1, 1, 0, 0, 0, 0, 0, ""},
    {6, 1, 20, 20, 200, 150, 0, ""}, {1, 2, 1, 0, 0, 0, 0, ""}, {6, 2, 10, 10, 100, 40, 0, ""},
    {1, 3, 1, 0, 0, 0, 0, ""}, {6, 3, 10, 60, 120, 30, 0, ""}, {1, 4, 0, 0, 0, 0, 0, ""},
    {6, 4, 250, 30, 100, 80, 0, ""}, {1, 5, 1, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {141, 1, 0, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""}, {145, 0, 0, 0, 0, 0, 0, ""},
    {142, 1, 8, 0, 3, 0, 0, ""}, {149, 1, 16, 0, 0, 0, 0, ""}, {141, 1, 0, 0, 0, 0, 0, ""},
    {55, 0, 0, 0, 0, 0, 0, ""}, {141, 1, 0, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""}, {148, 5, 0, 0, 0, 0, 0, ""},
    {50, 5, 10, 10, 5, 4, 2, ""}, {50, 5, 10, 10, 5, 4, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {31, 5, 0, 0, 0, 0, 0, ""}, {142, 1, 8, 0, 1, 0, 0, ""}, {149, 1, 16, 0, 0, 0, 0, ""},
    {141, 1, 0, 0, 0, 0, 0, ""}, {142, 1, 8, 0, 1, 0, 0, ""}, {149, 1, 16, 0, 0, 0, 0, ""},
    {141, 1, 0, 0, 0, 0, 0, ""}, {142, 1, 8, 0, 1, 0, 0, ""}, {149, 1, 16, 0, 0, 0, 0, ""},
    {141, 1, 0, 0, 0, 0, 0, ""}, {148, -1, 0, 0, 0, 0, 0, ""}, {50, 1, 195, 5, 195, 5, 0, ""},
    {141, 1, 0, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""}, {22, 1, 1, 0, 0, 0, 0, ""}, {147, 1, 0, 0, 0, 0, 0, ""},
    {50, 1, 195, 5, 195, 5, 0, ""}, {145, 0, 0, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {147, -1, -1, 0, 0, 0, 0, ""}, {22, 1, 1, 0, 0, 0, 0, ""}, {142, 1, 8, 0, 3, 0, 0, ""},
    {141, 1, 0, 0, 0, 0, 0, ""}, {50, 1, 5, 5, 5, 5, 0, ""}, {50, 1, 100, 100, 100, 100, 0, ""},
    {50, 1, 100, 100, 90, 95, 2, ""}, {55, 0, 0, 0, 0, 0, 0, ""}, {142, 1, 0, 0, 0, 0, 0, ""},
    {141, 1, 0, 0, 0, 0, 0, ""}, {6, 0, 0, 0, 600, 400, 0, ""}, {142, 1, 4, 0, 0, 0, 0, ""},
    {55, 0, 0, 0, 0, 0, 0, ""}, {142, 1, 5, 0, 0, 0, 0, ""}, {142, 1, 7, 0, 0, 0, 0, ""},
    {142, 1, 2, 7, 0, 0, 0, ""}, {145, 0, 0, 0, 0, 0, 0, ""}, {140, -1, 0, 0, 0, 0, 0, "Win2"},
    {1, 9, 0, 0, 0, 0, 0, ""}, {6, 9, 40, 40, 150, 150, 0, ""}, {142, 1, 1, 0, 0, 0, 0, ""},
    {142, 9, 1, 0, 0, 0, 0, ""}, {141, 1, 0, 0, 0, 0, 0, ""}, {141, 9, 0, 0, 0, 0, 0, ""},
    {147, 1, 0, 0, 0, 0, 0, ""}, {142, 1, 1, 0, 0, 0, 0, ""}, {142, 9, 1, 0, 0, 0, 0, ""},
    {147, -1, -1, 0, 0, 0, 0, ""}, {142, 1, 1, 0, 0, 0, 0, ""}, {142, 9, 1, 0, 0, 0, 0, ""},
    {142, 1, 3, 0, 0, 0, 0, ""}, {142, 1, 1, 0, 0, 0, 0, ""}, {142, 9, 1, 0, 0, 0, 0, ""},
    {145, 0, 0, 0, 0, 0, 0, ""}, {22, 9, 0, 0, 0, 0, 0, ""}, {142, 1, 1, 0, 0, 0, 0, ""},
    {142, 9, 1, 0, 0, 0, 0, ""}, {51, 9, 8, 0, 0, 0, 0, ""}, {142, 9, 1, 0, 0, 0, 0, ""}, {2, 3, 9, 0, 0, 0, 0, ""},
    {1, 3, -1, 0, 0, 0, 0, ""}, {142, 3, 1, 0, 0, 0, 0, ""}, {1, 3, 1, 0, 0, 0, 0, ""}, {2, 3, -1, 0, 0, 0, 0, ""},
    {148, 2, 0, 0, 0, 0, 0, ""}, {151, 2, 5, 5, 5, 5, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {141, 2, 0, 0, 0, 0, 0, ""}, {38, 2, 16, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {151, 2, 5, 5, 5, 5, 1, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {38, 2, 16, 0, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {145, 0, 0, 0, 0, 0, 0, ""}, {38, 2, 16, 0, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {38, 2, 16, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {145, 0, 0, 0, 0, 0, 0, ""}, {141, 2, 0, 0, 0, 0, 0, ""}, {151, 2, 5, 5, 5, 5, 2, ""},
    {151, 2, 5, 5, 5, 5, 42, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {151, 2, 5, 5, 5, 5, 43, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {151, 2, 5, 5, 5, 5, 6, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {145, 0, 0, 0, 0, 0, 0, ""}, {151, 2, 5, 5, 5, 5, 1, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {151, 2, 5, 5, 5, 5, 11, ""}, {148, -1, 0, 0, 0, 0, 0, ""}, {151, 2, 5, 5, 5, 5, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {148, 2, 0, 0, 0, 0, 0, ""}, {143, 2, 4, 1, 0, 0, 0, ""},
    {151, 2, 5, 5, 5, 5, 0, ""}, {38, 2, 16, 0, 0, 0, 0, ""}, {151, 2, 5, 5, 5, 5, 1, ""},
    {38, 2, 16, 0, 0, 0, 0, ""}, {38, 2, 16, 0, 0, 0, 0, ""}, {38, 2, 16, 0, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {145, 0, 0, 0, 0, 0, 0, ""}, {148, -1, 0, 0, 0, 0, 0, ""},
    {151, 1, 190, 2, 190, 2, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""}, {22, 1, 1, 0, 0, 0, 0, ""},
    {147, 1, 0, 0, 0, 0, 0, ""}, {151, 1, 190, 2, 190, 2, 0, ""}, {145, 0, 0, 0, 0, 0, 0, ""},
    {147, -1, -1, 0, 0, 0, 0, ""}, {22, 1, 1, 0, 0, 0, 0, ""}, {151, 1, 1, 1, 1, 1, 0, ""},
    {151, 1, 1, 1, 1, 1, 2, ""}, {151, 5, 3, 3, 1, 1, 2, ""}, {148, 5, 0, 0, 0, 0, 0, ""},
    {151, 5, 3, 3, 1, 1, 2, ""}, {151, 5, 3, 3, 1, 1, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {148, -1, 0, 0, 0, 0, 0, ""}, {148, 2, 0, 0, 0, 0, 0, ""}, {50, 2, 5, 5, 5, 5, 0, ""},
    {141, 2, 0, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {38, 2, 16, 0, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {50, 2, 5, 5, 5, 5, 1, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {38, 2, 16, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {145, 0, 0, 0, 0, 0, 0, ""},
    {38, 2, 16, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {141, 2, 0, 0, 0, 0, 0, ""},
    {50, 2, 5, 5, 5, 5, 42, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {50, 2, 5, 5, 5, 5, 43, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {50, 2, 5, 5, 5, 5, 6, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {145, 0, 0, 0, 0, 0, 0, ""}, {50, 2, 5, 5, 5, 5, 2, ""}, {50, 2, 5, 5, 5, 5, 3, ""},
    {148, -1, 0, 0, 0, 0, 0, ""}, {50, 2, 5, 5, 5, 5, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {24, 2, 0, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {38, 2, 16, 0, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {24, 2, 1, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {38, 2, 16, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {143, 2, 0, 3, 0, 0, 0, ""},
    {123, 2, 0, 0, 0, 0, 0, ""}, {143, 2, 0, 4, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""},
    {143, 2, 1, 0, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {143, 2, 0, 1, 0, 0, 0, ""},
    {143, 2, 0, 3, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {143, 2, 0, 0, 0, 0, 0, ""},
    {143, 2, 0, 4, 0, 0, 0, ""}, {123, 2, 0, 0, 0, 0, 0, ""}, {143, 2, 2, 1, 0, 0, 0, ""},
    {143, 2, 9, 0, 0, 0, 0, ""}, {143, 2, 3, 0, 0, 0, 0, ""}, {143, 2, 4, 1, 0, 0, 0, ""},
    {143, 2, 5, 65, 32, 0, 0, ""}, {141, 2, 0, 0, 0, 0, 0, ""}, {143, 2, 6, 0, 0, 0, 0, ""},
    {143, 2, 7, 0, 0, 0, 0, ""}, {143, 2, 8, 6, 0, 0, 0, ""}, {143, 2, 8, 2, 0, 0, 0, ""},
    {145, 0, 0, 0, 0, 0, 0, ""}, {141, 2, 0, 0, 0, 0, 0, ""}, {144, -1, 65, 0, 65, 0, 0, ""},
    {144, -1, 32, 66, 32, 0, 0, ""}, {144, -1, 0, 0, 5, 0, 0, ""}, {144, -1, 66, 32, 90, 0, 0, ""},
    {144, -1, 91, 64, 65, 0, 0, ""}, {144, -1, -3, 90, 97, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {4, 4, 120, 90, 0, 0, 0, ""}, {141, 3, 0, 0, 0, 0, 0, ""}, {28, 3, 0, 0, 0, 0, 0, "Hello"},
    {123, 3, 0, 0, 0, 0, 0, ""}, {140, -1, 2, 0, 0, 0, 0, "Lbl2"}, {1, 10, 0, 0, 0, 0, 0, ""},
    {123, 10, 0, 0, 0, 0, 0, ""}, {38, 0, 16, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {150, -1, 0, 0, 0, 0, 0, ""}, {54, 1, 0, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {145, 0, 0, 0, 0, 0, 0, ""}, {54, 9, 0, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""}, {145, 0, 0, 0, 0, 0, 0, ""},
};

// on the layers check's stand-ins, with an event dispatcher (and a threads module when there is none) for the run
static std::string Summary()
{
    System::Events::EventDispatcher *events = Root::m_pEventDispatcher;
    Root::m_pEventDispatcher = new System::Events::EventDispatcher();
    NamcoWorksApi::Threads::KrnThreadManager *threads = NamcoWorksApi::Threads::KrnThreadManager::m_pKernelModuleInst;
    NamcoWorksApi::Threads::KrnThreadManager *ownThreads = nullptr;
    if (threads == nullptr)
        ownThreads = new NamcoWorksApi::Threads::KrnThreadManager();
    std::string summary = RunWith(script, sizeof(script) / sizeof(script[0]), Op);
    Root::Events()->Update();
    Root::Events()->Update();
    delete Root::m_pEventDispatcher;
    Root::m_pEventDispatcher = events;
    if (ownThreads != nullptr) {
        delete ownThreads;
        NamcoWorksApi::Threads::KrnThreadManager::m_pKernelModuleInst = threads;
    }
    return summary;
}

}
