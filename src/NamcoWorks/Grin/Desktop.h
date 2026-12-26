// NamcoWorks::Grin::Desktop (libfmk.so, arm64): the root widget of the user interface. Each update it reads the touch,
// key, trackball and accelerometer events, turns each finger's touches into the widgets' touch events (presses, drags,
// flicks, long and double taps, scrolling), and keeps the focus, the capture, the modal widgets and the context menus.
// It paints the background (or a wallpaper), the widgets, the context menus and the text cursor, and draws the widgets
// asked for into textures first.
#pragma once
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/Grin/Features.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"

namespace NamcoWorks { namespace System { namespace Rendering { class RenderContext; } } }
namespace NamcoWorks { namespace System { namespace Importers { class ImageData; } } }

namespace NamcoWorks { namespace Grin {

namespace Standard { class Timer; }
namespace Layers { class ImageLayer; }
class TouchInputEvent;

// The state of one finger's touches: the widgets it is tied to and its last 32 events
class CIndexedCaptureBlock
{
public:
    struct _tIndexedEvent {
        short type, x, y;   // 0x0
        long long time;     // 0x8
    };

    Widget *m_pCapture;         // 0x00: the widget pressed
    Widget *m_pScrollH;         // 0x08: its nearest parent that scrolls across (first finger only)
    Widget *m_pScrollV;         // 0x10: its nearest parent that scrolls up and down
    Widget *m_pHovered;         // 0x18: under the finger; cleared when the widget is deleted
    TouchOutputEvent m_LastEvent;   // 0x20
    NamcoWorksApi::Types::Array<_tIndexedEvent> m_Events;   // 0x38: up to 32, then a ring
    int m_iNextEvent;           // 0x68: the ring's next slot

    CIndexedCaptureBlock();
    CIndexedCaptureBlock(const CIndexedCaptureBlock &other);
    ~CIndexedCaptureBlock();
    CIndexedCaptureBlock &operator=(const CIndexedCaptureBlock &other);

    void SetHoveredWidget(Widget *widget);
    void OnTargetDeleted(void *widget);
    static void __CIndexedCaptureBlock_OnTargetDeleted(void *block, void *widget);
    void Push(short type, short x, short y, long long time);
    void Last(int back, short *x, short *y);
};

class Desktop : public Widget, public Features::SupportsKeyInput
{
public:
    NamcoWorksApi::Types::Array<Widget *> m_SystemAreas;    // 0x548: widgets along the screen's edges
    Widget *m_pCapture;                                     // 0x578
    Widget *m_pFocus;                                       // 0x580
    NamcoWorksApi::Types::Array<CIndexedCaptureBlock> m_CaptureBlocks;  // 0x588: one per finger
    int m_iCursorX;                                         // 0x5b8: the last touch, in desktop pixels; context
    int m_iCursorY;                                         // 0x5bc  menus open there
    NamcoWorksApi::Types::Array<Widget *> m_ModalWidgets;   // 0x5c0: the last is shown
    Widget *m_pFullScreen;                                  // 0x5f0
    NamcoWorksApi::Types::nwRectT<int> m_FullScreenLayout;  // 0x5f8: where the full screen widget was before
    bool m_bPaintChildren;                                  // 0x608: cleared when the full screen widget paints
    bool m_bShowTextCursor;                                 // 0x609: the focused widget edits text
    Widget *m_pSearchWidget;                                // 0x610: Standard::SearchWidget
    Widget *m_pMessageBox;                                  // 0x618: Macros::MessageBox
    Widget *m_pActiveWindow;                                // 0x620
    Standard::Timer *m_pTimer;                              // 0x628: 400 ms, blinks the text cursor
    NamcoWorksApi::Types::Color m_cTextCursorColor;         // 0x630: the focused widget's text colour; alpha 0 or 0xa0
    NamcoWorksApi::Types::Array<int> m_TouchCoords;         // 0x638: x and y of this update's touches (or the last)
    int m_i668;                                             // 0x668: cleared each update, not read
    bool m_b66c;                                            // 0x66c: cleared each update, not read
    long long m_nLastTapTime;                               // 0x670: the first finger's last press
    bool m_bLongPressDone;                                  // 0x678: cleared by a press, set again by anything else
    int m_iLastTapX;                                        // 0x67c
    int m_iLastTapY;                                        // 0x680
    int m_iScrollSpeedX;                                    // 0x684: the averaged drag, pixels per event
    int m_iScrollSpeedY;                                    // 0x688
    long long m_nScrollTime;                                // 0x690: of the last drag
    long long m_nScrollWeight;                              // 0x698: the time the speed was averaged over
    int m_iTouchStartX;                                     // 0x6a0: where the first finger went down
    int m_iTouchStartY;                                     // 0x6a4
    NamcoWorksApi::Types::Array<Widget *> m_ContextMenus;   // 0x6a8: the menus open, in order
    bool m_bKeyState[0x100];                                // 0x6d8: held
    bool m_bKeyPressed[0x100];                              // 0x7d8: went down this update
    bool m_bKeyReleased[0x100];                             // 0x8d8: went up this update
    int m_iScrollLock;                                      // 0xa58: 1 across, 2 up and down, 3 both, 0 not yet
    NamcoWorksApi::Types::Array<Widget *> m_PrerenderQueue;                     // 0xa60
    NamcoWorksApi::Types::Array<System::Rendering::RenderContext *> m_PrerenderContexts;   // 0xa90
    NamcoWorksApi::Types::Array<System::Importers::ImageData *> m_PrerenderImages;         // 0xac0
    NamcoWorksApi::Types::Array<Widget *> m_PrerenderedWidgets;                 // 0xaf0
    Layers::ImageLayer *m_pWallpaper;                       // 0xb20

    static Desktop *m_pInstance;    // 0x5be1e0: the desktop made last
    static System::Reflection::ClassDesc *CD;

    Desktop(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Desktop() override;
    NamcoWorksApi::Types::String GetDescription() override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void Paint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPrePaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPostPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void Show(bool show) override;
    virtual void PrepareView(System::Rendering::Renderer *renderer);                            // 0x248
    virtual void FlushView(System::Rendering::Renderer *renderer, Appearance *appearance);      // 0x250
    bool OnKeyInput(int key, int character, bool pressed) override;                             // 0x258

    void LoadDefaults();
    void SetWallpaper(char *name);
    static void OnRotate();
    static void OnContextDestroyed();

    Widget *GetCapture();
    void SetCapture(Widget *widget);
    Widget *GetFocus();
    void SetFocus(Widget *widget);
    Widget *GetModalWidget();
    void ShowModal(Widget *widget, Widget *parent);
    void RemoveFromModalList(Widget *widget, Widget *parent);
    bool ShowContextMenu(bool show, bool submenu);
    void UpdateContextMenus(long long ticks);
    bool OnTouchContextMenus(TouchOutputEvent *event);
    void PaintContextMenus(System::Rendering::Renderer *renderer, Appearance *appearance);
    Widget *GetFullScreen();
    void SetFullScreen(Widget *widget, bool fullScreen);
    Widget *GetActiveWindow();
    void SetActiveWindow(Widget *widget);
    void RegisterSystemArea(Widget *widget);
    void UnregisterSystemArea(Widget *widget);
    NamcoWorksApi::Types::nwRectT<int> GetNonSystemArea();

    void TranslateInputEvents();
    void ProcessGestures(TouchOutputEvent &event, TouchInputEvent *input, TouchInputEvent *next);
    void TranslateTouches(TouchOutputEvent &event);
    void TranslateTouches(CIndexedCaptureBlock *block, TouchOutputEvent &event);
    bool TouchWidget(Widget *widget, TouchOutputEvent *event);
    void enterTouch(Widget *widget, TouchOutputEvent &event);
    void exitTouch(Widget *widget, TouchOutputEvent &event);
    void enterFly(Widget *widget, TouchOutputEvent &event);
    void exitFly(Widget *widget, TouchOutputEvent &event);
    int isDoubleTapProximity(TouchOutputEvent *event);
    Widget *GetScrollableParentH(Widget *widget);
    Widget *GetScrollableParentV(Widget *widget);
    void GetWidgetListAtPoint(const int &x, const int &y, NamcoWorksApi::Types::Array<Widget *> &list, Widget *root);
    Widget *GetWidgetAtPoint(const int &x, const int &y, Widget *root);
    void GetCursorCoords(int &x, int &y, Widget *widget);
    void GetTouchCoords(int &x, int &y, Widget *widget);
    Widget *GetHoveredWidget();
    void SetHoveredWidget(Widget *widget);
    CIndexedCaptureBlock *createAtIndex(unsigned int index);
    void NotifyDestroy(Widget *widget);

    void ProcessSystemKeys();
    int GetKeyState(int key, bool any);
    void SetKeyState(int key, bool state);
    bool KeyWasPressed(int key, bool noModifiers);
    bool KeyWasReleased(int key, bool noModifiers);

    void DrawTextCursor(System::Rendering::Renderer *renderer, Appearance *appearance);
    void PrerenderItem(Widget *widget, System::Rendering::Renderer *renderer, bool now);
    void RemovePrerenderedItem(Widget *widget);
    void RenderWidgetToTexture(Widget *widget, System::Rendering::Renderer *renderer, Appearance *appearance);
    System::Rendering::RenderContext *GetRenderContextForImage(System::Rendering::Renderer *renderer,
                                                               System::Importers::ImageData *image, Widget *widget);
    void DeleteRenderContextForImage(System::Rendering::Renderer *renderer, System::Importers::ImageData *image);
};

} }
