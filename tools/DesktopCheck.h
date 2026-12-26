// apktest: a scripted run of the desktop's input (Desktop, CIndexedCaptureBlock, Timer and the input events): touches
// turned into the widgets' presses, drags, double taps, long presses and leaving and entering, the gestures, each
// finger's last events, the hit tests, the input events read in an update (touches, keys, the trackball and the
// accelerometer), the tab key, modal and full screen widgets, the system areas, the active window, the context menus,
// the widgets queued to be drawn into textures and the text cursor's timer, on a stand-in desktop (a widget), appearance
// and renderer. The summary matches the one the game's own code gives for the same script. Painting is left out, and
// so is anything the clock decides (only one clock reading is used), as the clock here is the real one.
#pragma once
#include "WidgetCheck.h"
#include "NamcoWorks/Grin/InputEvents.h"
#include "NamcoWorks/Grin/Standard/Timer.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Events/EventDispatcher.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorksApi/Math/Vector3.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"

namespace DesktopCheck {

using namespace WidgetCheck;
using System::Configuration::DeviceProfile;
using System::Importers::ImageData;
using System::Kernel::Root;

// A renderer that draws nothing, logging the textures destroyed
struct TestRenderer : Renderer {
    void BeginFrame() override {}
    void Clear() override {}
    void Clear(int, int, int) override {}
    unsigned int CreateTexture(ImageData *) override { return 0; }
    void DestroyTexture(ImageData *p) override { L("dtex %d", p != nullptr); }
    void SetTexture(const int &, ImageData *) override {}
    void DrawLine(const NamcoWorksApi::Math::Vector3 &, const NamcoWorksApi::Math::Vector3 &) override {}
};

static TestRenderer *rend;
static Standard::Timer *timer;
static std::vector<ImageData *> pics;
static int PI(ImageData *p) { for (size_t i = 0; i < pics.size(); i++) if (pics[i] == p) return (int)i; return p ? -2 : -1; }

static void dstate()
{
    char b[6000]; int k = 0;
    Desktop *d = desk;
    k += snprintf(b + k, sizeof b - k, "DS cap=%d foc=%d cur=%d,%d tap=0,%d,%d,%d sp=%d,%d st=0,0 ts=%d,%d lock=%d fs=%d %d,%d,%d,%d act=%d a=%d",
                  I(d->m_pCapture), I(d->m_pFocus), d->m_iCursorX, d->m_iCursorY, d->m_bLongPressDone, d->m_iLastTapX, d->m_iLastTapY,
                  d->m_iScrollSpeedX, d->m_iScrollSpeedY, d->m_iTouchStartX, d->m_iTouchStartY, d->m_iScrollLock,
                  I(d->m_pFullScreen), d->m_FullScreenLayout.left, d->m_FullScreenLayout.top, d->m_FullScreenLayout.right, d->m_FullScreenLayout.bottom,
                  I(d->m_pActiveWindow), d->m_cTextCursorColor.a);
    k += snprintf(b + k, sizeof b - k, " tc");
    for (int i = 0; i < d->m_TouchCoords.m_nCount; i++) k += snprintf(b + k, sizeof b - k, " %d", d->m_TouchCoords[i]);
    k += snprintf(b + k, sizeof b - k, " mod");
    for (int i = 0; i < d->m_ModalWidgets.m_nCount; i++) k += snprintf(b + k, sizeof b - k, " %d", I(d->m_ModalWidgets[i]));
    k += snprintf(b + k, sizeof b - k, " sys");
    for (int i = 0; i < d->m_SystemAreas.m_nCount; i++) k += snprintf(b + k, sizeof b - k, " %d", I(d->m_SystemAreas[i]));
    k += snprintf(b + k, sizeof b - k, " cm");
    for (int i = 0; i < d->m_ContextMenus.m_nCount; i++) k += snprintf(b + k, sizeof b - k, " %d", I(d->m_ContextMenus[i]));
    k += snprintf(b + k, sizeof b - k, " pq");
    for (int i = 0; i < d->m_PrerenderQueue.m_nCount; i++) k += snprintf(b + k, sizeof b - k, " %d", I(d->m_PrerenderQueue[i]));
    k += snprintf(b + k, sizeof b - k, " pw");
    for (int i = 0; i < d->m_PrerenderedWidgets.m_nCount; i++) k += snprintf(b + k, sizeof b - k, " %d", I(d->m_PrerenderedWidgets[i]));
    k += snprintf(b + k, sizeof b - k, " pi");
    for (int i = 0; i < d->m_PrerenderImages.m_nCount; i++) k += snprintf(b + k, sizeof b - k, " %d", PI(d->m_PrerenderImages[i]));
    k += snprintf(b + k, sizeof b - k, " pc %d", d->m_PrerenderContexts.m_nCount);
    unsigned h = 0;
    for (int i = 0; i < 0x100; i++) h = h * 31 + d->m_bKeyState[i] + 2 * d->m_bKeyPressed[i] + 4 * d->m_bKeyReleased[i];
    k += snprintf(b + k, sizeof b - k, " keys %08x", h);
    L("%s", b);
    for (int n = 0; n < d->m_CaptureBlocks.m_nCount; n++) {
        CIndexedCaptureBlock &c = d->m_CaptureBlocks[n];
        TouchOutputEvent &e = c.m_LastEvent;
        k = snprintf(b, sizeof b, "BK %d cap=%d h=%d v=%d hov=%d ev=%d,%d,%d,%d,%d,%d,%d,%d,%d next=%d n=%d", n, I(c.m_pCapture), I(c.m_pScrollH),
                     I(c.m_pScrollV), I(c.m_pHovered), e.m_iX, e.m_iY, e.m_iLastX, e.m_iLastY, e.m_iField8, e.m_iFieldA, e.m_eType, e.m_iFieldE,
                     e.m_iIndex, c.m_iNextEvent, c.m_Events.m_nCount);
        for (int i = 0; i < c.m_Events.m_nCount; i++)
            k += snprintf(b + k, sizeof b - k, " %d:%d:%d:0", c.m_Events[i].type, c.m_Events[i].x, c.m_Events[i].y);
        L("%s", b);
    }
}

static void LE(const char *n, TouchOutputEvent &e)
{
    L("%s %d %d %d %d %d %d %d %d %d", n, e.m_iX, e.m_iY, e.m_iLastX, e.m_iLastY, e.m_iField8, e.m_iFieldA, e.m_eType, e.m_iFieldE, e.m_iIndex);
}

static TouchOutputEvent MK(int x, int y, int lx, int ly, int t)
{
    TouchOutputEvent e;
    e.m_iX = (short)x; e.m_iY = (short)y; e.m_iLastX = (short)lx; e.m_iLastY = (short)ly;
    e.m_eType = (short)(t % 100); e.m_iIndex = (short)(t / 100);
    return e;
}

static void Op(int op, int a, int b, int c, int d, int e, int f, const char *s)
{
    Widget *A = a >= 0 && a < (int)items.size() ? items[a] : nullptr;
    Widget *Bw = b >= 0 && b < (int)items.size() ? items[b] : nullptr;
    switch (op) {
    case 200: { TouchOutputEvent ev = MK(b, c, d, e, f); desk->TranslateTouches(ev); LE("TT", ev); dstate(); break; }
    case 201: { TouchOutputEvent ev = MK(b, c, d, e, f); TouchInputEvent *in = new TouchInputEvent(); in->m_iIndex = (short)a;
                desk->ProcessGestures(ev, in, nullptr); delete in; LE("PG", ev); dstate(); break; }
    case 202: desk->createAtIndex(a)->Push((short)b, (short)c, (short)d, e); dstate(); break;
    case 203: { short x = 7, y = 7; desk->createAtIndex(a)->Last(b, &x, &y); L("LAST %d %d", x, y); break; }
    case 205: { int x = b, y = c; Array<Widget *> list; desk->GetWidgetListAtPoint(x, y, list, d >= 0 ? items[d] : nullptr);
                char t[400]; int k = snprintf(t, sizeof t, "WL");
                for (int i = 0; i < list.m_nCount; i++) k += snprintf(t + k, sizeof t - k, " %d", I(list[i]));
                L("%s at %d", t, I(desk->GetWidgetAtPoint(x, y, d >= 0 ? items[d] : nullptr))); break; }
    case 206: desk->SetFullScreen(A, b != 0); dstate(); break;
    case 207: if (b) desk->RegisterSystemArea(A); else desk->UnregisterSystemArea(A); dstate(); break;
    case 208: { nwRectT<int> r = desk->GetNonSystemArea(); L("NSA %d %d %d %d", r.left, r.top, r.right, r.bottom); break; }
    case 209: desk->ShowModal(A, Bw); dstate(); break;
    case 210: desk->RemoveFromModalList(A, Bw); dstate(); break;
    case 211: desk->SetActiveWindow(A); dstate(); break;
    case 212: desk->m_bKeyPressed[b] = c != 0; desk->m_bKeyReleased[b] = d != 0;
              Widget::Modifiers::Alt = (e & 1) != 0; Widget::Modifiers::Control = (e & 2) != 0; Widget::Modifiers::Shift = (e & 4) != 0;
              L("KW %d %d %d %d", desk->KeyWasPressed(b, false), desk->KeyWasPressed(b, true), desk->KeyWasReleased(b, false), desk->KeyWasReleased(b, true));
              desk->SetKeyState(b, true); L("KS %d", desk->GetKeyState(b, false)); break;
    case 213: SendKeyFromVirtualKeyboard(b, c, d != 0); break;
    case 214: Root::Events()->Update(); break;
    case 215: desk->ProcessSystemKeys(); dstate(); break;
    case 216: Root::Events()->BroadcastEvent(new TouchInputEvent(nullptr, (short)b, (short)c, (short)d, (short)e)); break;
    case 217: desk->TranslateInputEvents(); dstate(); break;
    case 218: rend->m_fRasterScaleX = (float)b / 4.0f; rend->m_fRasterScaleY = (float)c / 4.0f; break;
    case 219: { int r = desk->Desktop::OnUpdate(b); L("UPD %d", r); dstate(); break; }
    case 220: timer = new Standard::Timer(b, desk, c); desk->m_pTimer = timer;
              L("TM %lld %lld %d", timer->GetIdentifier(), timer->GetInterval(), I(timer->GetParent())); break;
    case 221: { int r = timer->OnUpdate(b); L("TU %d %lld", r, timer->m_nElapsed); break; }
    case 222: timer->Pause(); break;
    case 223: timer->Resume(b != 0); L("TU %d %lld", timer->m_bPaused, timer->m_nElapsed); break;
    case 226: desk->m_ContextMenus.Add(A); dstate(); break;
    case 230: desk->PrerenderItem(A, nullptr, false); dstate(); break;
    case 231: while ((int)pics.size() <= b) pics.push_back((ImageData *)calloc(1, sizeof(ImageData)));
              L("RC %d", desk->GetRenderContextForImage(nullptr, pics[b], A) != nullptr); dstate(); break;
    case 232: desk->DeleteRenderContextForImage(nullptr, b >= 0 && b < (int)pics.size() ? pics[b] : nullptr); dstate(); break;
    case 233: A->m_pPrerendered = b >= 0 && b < (int)pics.size() ? pics[b] : nullptr; desk->RemovePrerenderedItem(A); dstate(); break;
    case 234: { desk->Desktop::Show(b != 0); unsigned sx, sy; memcpy(&sx, &rend->m_fRasterScaleX, 4); memcpy(&sy, &rend->m_fRasterScaleY, 4);
                L("SC %08x %08x", sx, sy); dstate(); break; }
    case 235: { TouchOutputEvent ev = MK(b, c, d, e, f); L("TW %d", desk->TouchWidget(A, &ev)); LE("TWE", ev);
                ev = MK(b, c, d, e, f); desk->enterTouch(A, ev); desk->exitTouch(A, ev); desk->enterFly(A, ev); desk->exitFly(A, ev);
                L("DT %d", desk->isDoubleTapProximity(&ev)); break; }
    case 236: { int x = 0, y = 0; desk->GetCursorCoords(x, y, A); L("CC %d %d", x, y); desk->GetTouchCoords(x, y, A); L("TC %d %d", x, y);
                L("SP %d %d", I(desk->GetScrollableParentH(A)), I(desk->GetScrollableParentV(A))); break; }
    case 237: SendTrackBallEvent((float)b, (float)c, d != 0); SendAccelerometerEvent((float)b, (float)c, (float)d); break;
    case 238: desk->m_bLongPressDone = b != 0; desk->m_nLastTapTime = c; break;
    default: WidgetCheck::Op(op, a, b, c, d, e, f, s); break;
    }
}

static const Step script[] = {
    {0, -1, 0, 0, 0, 0, 0, "Root"}, {0, -1, 0, 0, 0, 0, 0, "Panel"}, {0, -1, 0, 0, 0, 0, 0, "Button A"},
    {0, -1, 0, 0, 0, 0, 0, "Button B"}, {0, -1, 0, 0, 0, 0, 0, "List"}, {0, -1, 0, 0, 0, 0, 0, "Item"},
    {1, 1, 0, 0, 0, 0, 0, ""}, {58, 1, 1, 0, 0, 0, 0, ""}, {6, 1, 0, 0, 480, 320, 0, ""}, {1, 2, 1, 0, 0, 0, 0, ""},
    {6, 2, 10, 20, 200, 200, 0, ""}, {31, 2, 30, 30, 0, 0, 0, ""}, {1, 3, 2, 0, 0, 0, 0, ""},
    {6, 3, 15, 25, 100, 40, 0, ""}, {1, 4, 1, 0, 0, 0, 0, ""}, {6, 4, 250, 30, 120, 50, 0, ""},
    {1, 5, 1, 0, 0, 0, 0, ""}, {6, 5, 250, 120, 200, 100, 0, ""}, {1, 6, 5, 0, 0, 0, 0, ""},
    {6, 6, 0, 0, 500, 60, 0, ""}, {6, 5, 250, 120, 200, 100, 0, ""}, {31, 5, 20, 0, 0, 0, 0, ""},
    {55, 0, 0, 0, 0, 0, 0, ""}, {39, 2, 0, 0, 0, 0, 0, ""}, {39, 5, 0, 0, 0, 0, 0, ""}, {39, 6, 0, 0, 0, 0, 0, ""},
    {236, 3, 0, 0, 0, 0, 0, ""}, {236, 6, 0, 0, 0, 0, 0, ""}, {236, 4, 0, 0, 0, 0, 0, ""},
    {205, -1, 20, 30, -1, 0, 0, ""}, {205, -1, 260, 130, -1, 0, 0, ""}, {205, -1, 600, 30, -1, 0, 0, ""},
    {205, -1, 30, 30, 2, 0, 0, ""}, {235, 3, 5, 6, 5, 6, 0, ""}, {235, 0, 5, 6, 5, 6, 2, ""},
    {202, 0, 0, 10, 20, 5, 0, ""}, {202, 0, 2, 11, 21, 6, 0, ""}, {203, 0, 0, 0, 0, 0, 0, ""},
    {203, 0, 1, 0, 0, 0, 0, ""}, {203, 0, 2, 0, 0, 0, 0, ""}, {203, 0, 40, 0, 0, 0, 0, ""},
    {201, 0, 30, 40, 0, 0, 0, ""}, {201, 0, 33, 45, 0, 0, 0, ""}, {201, 0, 50, 60, 0, 0, 2, ""},
    {201, 0, 13, 23, 0, 0, 2, ""}, {201, 0, 7, 9, 0, 0, 10, ""}, {201, 0, 7, 9, 0, 0, 1, ""},
    {200, -1, 30, 50, 30, 50, 0, ""}, {200, -1, 30, 60, 30, 50, 2, ""}, {200, -1, 31, 90, 30, 60, 2, ""},
    {200, -1, 31, 130, 31, 90, 2, ""}, {200, -1, 31, 130, 31, 130, 1, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {200, -1, 300, 150, 300, 150, 0, ""}, {200, -1, 280, 152, 300, 150, 2, ""}, {200, -1, 240, 153, 280, 152, 2, ""},
    {200, -1, 240, 153, 240, 153, 1, ""}, {55, 0, 0, 0, 0, 0, 0, ""}, {200, -1, 260, 40, 260, 40, 0, ""},
    {200, -1, 600, 40, 260, 40, 2, ""}, {200, -1, 600, 40, 600, 40, 1, ""}, {200, -1, 270, 45, 270, 45, 7, ""},
    {200, -1, 270, 45, 270, 45, 1, ""}, {200, -1, 270, 45, 270, 45, 11, ""}, {200, -1, 40, 40, 270, 45, 2, ""},
    {200, -1, 40, 40, 40, 40, 1, ""}, {218, -1, 8, 8, 0, 0, 0, ""}, {216, -1, 0, 0, 100, 200, 0, ""},
    {216, -1, 2, 0, 104, 204, 0, ""}, {214, 0, 0, 0, 0, 0, 0, ""}, {217, 0, 0, 0, 0, 0, 0, ""},
    {216, -1, 1, 0, 104, 204, 0, ""}, {214, 0, 0, 0, 0, 0, 0, ""}, {217, 0, 0, 0, 0, 0, 0, ""},
    {214, 0, 0, 0, 0, 0, 0, ""}, {217, 0, 0, 0, 0, 0, 0, ""}, {218, -1, 6, 5, 0, 0, 0, ""},
    {216, -1, 0, 0, 100, 200, 0, ""}, {214, 0, 0, 0, 0, 0, 0, ""}, {217, 0, 0, 0, 0, 0, 0, ""},
    {218, -1, 4, 4, 0, 0, 0, ""}, {238, -1, 0, 0, 0, 0, 0, ""}, {219, -1, 16, 0, 0, 0, 0, ""},
    {238, -1, 0, 0, 0, 0, 0, ""}, {219, -1, 16, 0, 0, 0, 0, ""}, {25, 3, 1, 0, 0, 0, 0, ""},
    {25, 4, 1, 0, 0, 0, 0, ""}, {213, -1, 1033, 0, 1, 0, 0, ""}, {213, -1, 65, 65, 1, 0, 0, ""},
    {214, 0, 0, 0, 0, 0, 0, ""}, {215, 0, 0, 0, 0, 0, 0, ""}, {213, -1, 1033, 0, 0, 0, 0, ""},
    {214, 0, 0, 0, 0, 0, 0, ""}, {215, 0, 0, 0, 0, 0, 0, ""}, {213, -1, 1033, 0, 1, 0, 0, ""},
    {214, 0, 0, 0, 0, 0, 0, ""}, {215, 0, 0, 0, 0, 0, 0, ""}, {237, -1, 3, 4, 1, 0, 0, ""},
    {214, 0, 0, 0, 0, 0, 0, ""}, {217, 0, 0, 0, 0, 0, 0, ""}, {212, -1, 65, 1, 0, 0, 0, ""},
    {212, -1, 65, 1, 1, 1, 0, ""}, {212, -1, 66, 0, 1, 4, 0, ""}, {212, -1, 65, 1, 1, 0, 0, ""},
    {220, -1, 7, 400, 0, 0, 0, ""}, {221, -1, 100, 0, 0, 0, 0, ""}, {221, -1, 350, 0, 0, 0, 0, ""},
    {214, 0, 0, 0, 0, 0, 0, ""}, {219, -1, 16, 0, 0, 0, 0, ""}, {221, -1, 1000, 0, 0, 0, 0, ""},
    {214, 0, 0, 0, 0, 0, 0, ""}, {219, -1, 16, 0, 0, 0, 0, ""}, {222, 0, 0, 0, 0, 0, 0, ""},
    {221, -1, 500, 0, 0, 0, 0, ""}, {223, -1, 0, 0, 0, 0, 0, ""}, {223, -1, 1, 0, 0, 0, 0, ""},
    {214, 0, 0, 0, 0, 0, 0, ""}, {219, -1, 16, 0, 0, 0, 0, ""}, {209, 4, -1, 0, 0, 0, 0, ""},
    {209, 6, 1, 0, 0, 0, 0, ""}, {200, -1, 10, 10, 10, 10, 0, ""}, {210, 4, -1, 0, 0, 0, 0, ""},
    {209, 3, -1, 0, 0, 0, 0, ""}, {210, 3, -1, 0, 0, 0, 0, ""}, {209, -1, -1, 0, 0, 0, 0, ""},
    {55, 0, 0, 0, 0, 0, 0, ""}, {206, 4, 1, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""}, {206, 4, 1, 0, 0, 0, 0, ""},
    {206, 3, 0, 0, 0, 0, 0, ""}, {206, 4, 0, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {206, 3, 1, 0, 0, 0, 0, ""}, {206, 6, 1, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""},
    {206, 6, 0, 0, 0, 0, 0, ""}, {55, 0, 0, 0, 0, 0, 0, ""}, {207, 4, 1, 0, 0, 0, 0, ""},
    {207, 4, 1, 0, 0, 0, 0, ""}, {208, 0, 0, 0, 0, 0, 0, ""}, {207, 5, 1, 0, 0, 0, 0, ""},
    {208, 0, 0, 0, 0, 0, 0, ""}, {207, 3, 1, 0, 0, 0, 0, ""}, {208, 0, 0, 0, 0, 0, 0, ""},
    {207, 4, 0, 0, 0, 0, 0, ""}, {208, 0, 0, 0, 0, 0, 0, ""}, {211, 3, 0, 0, 0, 0, 0, ""},
    {211, 3, 0, 0, 0, 0, 0, ""}, {211, 0, 0, 0, 0, 0, 0, ""}, {211, -1, 0, 0, 0, 0, 0, ""},
    {226, 4, 0, 0, 0, 0, 0, ""}, {205, -1, 260, 40, -1, 0, 0, ""}, {205, -1, 20, 30, -1, 0, 0, ""},
    {200, -1, 260, 40, 260, 40, 0, ""}, {200, -1, 260, 40, 260, 40, 1, ""}, {234, -1, 1, 0, 0, 0, 0, ""},
    {55, 0, 0, 0, 0, 0, 0, ""}, {230, 3, 0, 0, 0, 0, 0, ""}, {230, 3, 0, 0, 0, 0, 0, ""},
    {230, 4, 0, 0, 0, 0, 0, ""}, {231, 3, 0, 0, 0, 0, 0, ""}, {231, 4, 1, 0, 0, 0, 0, ""},
    {231, 3, 0, 0, 0, 0, 0, ""}, {232, -1, 1, 0, 0, 0, 0, ""}, {232, -1, 5, 0, 0, 0, 0, ""},
    {233, 4, 1, 0, 0, 0, 0, ""}, {233, 3, -1, 0, 0, 0, 0, ""}, {233, 3, 0, 0, 0, 0, 0, ""},
    {230, 6, 0, 0, 0, 0, 0, ""}, {233, 6, 2, 0, 0, 0, 0, ""}, {233, 3, -1, 0, 0, 0, 0, ""},
    {233, 4, -1, 0, 0, 0, 0, ""}, {233, 6, -1, 0, 0, 0, 0, ""}, {54, 2, 0, 0, 0, 0, 0, ""},
    {55, 0, 0, 0, 0, 0, 0, ""},
};

// The desktop is a widget with the desktop's members made valid one by one (the desktop itself needs the appearance's
// files); the threads module, event dispatcher, screen size and renderer are stand-ins for the run, and everything is
// put back and deleted afterwards
static std::string Summary()
{
    out.clear();
    logging = true;
    app = new TestAppearance();
    app->m_pCreator = nullptr;
    rend = new TestRenderer();
    rend->m_fRasterScaleX = 1.0f;
    rend->m_fRasterScaleY = 1.0f;
    void *memory = calloc(1, sizeof(Desktop));
    TW *self = new (memory) TW("Desktop");
    desk = (Desktop *)(Widget *)self;
    items.push_back(self);
    idx[self] = 0;
    new (&desk->m_SystemAreas) Array<Widget *>();
    new (&desk->m_CaptureBlocks) Array<CIndexedCaptureBlock>();
    new (&desk->m_ModalWidgets) Array<Widget *>();
    new (&desk->m_TouchCoords) Array<int>();
    new (&desk->m_ContextMenus) Array<Widget *>();
    new (&desk->m_PrerenderQueue) Array<Widget *>();
    new (&desk->m_PrerenderContexts) Array<System::Rendering::RenderContext *>();
    new (&desk->m_PrerenderImages) Array<ImageData *>();
    new (&desk->m_PrerenderedWidgets) Array<Widget *>();
    desk->m_pAppearance = app;
    desk->m_Layout = nwRectT<int>(0, 0, 480, 320);
    Desktop *previous = Desktop::m_pInstance;
    Desktop::m_pInstance = desk;
    int width = DeviceProfile::m_nScreenWidth, height = DeviceProfile::m_nScreenHeight;
    DeviceProfile::m_nScreenWidth = 480;
    DeviceProfile::m_nScreenHeight = 320;
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    Renderer::m_pKernelModuleInst = rend;
    System::Events::EventDispatcher *events = Root::m_pEventDispatcher;
    Root::m_pEventDispatcher = new System::Events::EventDispatcher();
    NamcoWorksApi::Threads::KrnThreadManager *threads = NamcoWorksApi::Threads::KrnThreadManager::m_pKernelModuleInst;
    NamcoWorksApi::Threads::KrnThreadManager *ownThreads = nullptr;
    if (threads == nullptr)
        ownThreads = new NamcoWorksApi::Threads::KrnThreadManager();
    for (const Step &step : script)
        Op(step.op, step.a, step.b, step.c, step.d, step.e, step.f, step.s);
    std::string summary = out;
    logging = false;
    Root::Events()->Update();
    Root::Events()->Update();
    if (timer != nullptr) {
        delete timer;
        timer = nullptr;
    }
    while (desk->m_Children.m_nCount != 0)
        desk->m_Children[0]->SetParent(nullptr);
    for (size_t n = 1; n < items.size(); n++)
        if (items[n] != nullptr && items[n]->m_pParent == nullptr)
            delete items[n];
    desk->m_SystemAreas.~Array<Widget *>();
    desk->m_CaptureBlocks.~Array<CIndexedCaptureBlock>();
    desk->m_ModalWidgets.~Array<Widget *>();
    desk->m_TouchCoords.~Array<int>();
    desk->m_ContextMenus.~Array<Widget *>();
    desk->m_PrerenderQueue.~Array<Widget *>();
    desk->m_PrerenderContexts.~Array<System::Rendering::RenderContext *>();
    desk->m_PrerenderImages.~Array<ImageData *>();
    desk->m_PrerenderedWidgets.~Array<Widget *>();
    Desktop::m_pInstance = previous;
    self->~TW();
    free(memory);
    items.clear();
    idx.clear();
    for (ImageData *p : pics)
        free(p);
    pics.clear();
    delete Root::m_pEventDispatcher;
    Root::m_pEventDispatcher = events;
    if (ownThreads != nullptr) {
        delete ownThreads;
        NamcoWorksApi::Threads::KrnThreadManager::m_pKernelModuleInst = threads;
    }
    Renderer::m_pKernelModuleInst = renderer;
    delete rend;
    DeviceProfile::m_nScreenWidth = width;
    DeviceProfile::m_nScreenHeight = height;
    desk = nullptr;
    delete app;
    app = nullptr;
    return summary;
}

}
