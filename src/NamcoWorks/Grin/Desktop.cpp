// NamcoWorks::Grin::Desktop and CIndexedCaptureBlock, from libfmk.so (arm64). Addresses are Ghidra's (image base
// 0x100000).
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/Grin/InputEvents.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Standard/Timer.h"
#include "NamcoWorks/Grin/Standard/SelectableList.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Rendering/RenderContext.h"
#include "NamcoWorksApi/Math/Transform.h"
#include "NamcoWorksApi/Time/HighResTimer.h"
#include "Platform/Log.h"
#include <climits>
#include <cmath>
#include <cstdlib>

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Time::HighResTimer;
using System::Configuration::DeviceProfile;
using System::Events::EventDispatcher;
using System::Events::EventHandlerClass;
using System::Events::GenericEvent;
using System::Importers::ImageData;
using System::Kernel::Root;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Rendering::RenderContext;
using System::Rendering::Renderer;

// fcvtzs: a float to an int, saturating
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

Desktop *Desktop::m_pInstance;
ClassDesc *Desktop::CD;

// ---------------------------------------------------------------- CIndexedCaptureBlock

// no symbol in the game (inlined into Desktop::createAtIndex): everything zero
CIndexedCaptureBlock::CIndexedCaptureBlock()
{
    m_pCapture = nullptr;
    m_pScrollH = nullptr;
    m_pScrollV = nullptr;
    m_pHovered = nullptr;
    m_iNextEvent = 0;
}

// 0x34841c: the hovered widget is copied without a delete handler of the copy's own
CIndexedCaptureBlock::CIndexedCaptureBlock(const CIndexedCaptureBlock &other)
{
    m_pCapture = other.m_pCapture;
    m_pScrollH = other.m_pScrollH;
    m_pScrollV = other.m_pScrollV;
    m_pHovered = other.m_pHovered;
    m_LastEvent = other.m_LastEvent;
    m_Events.m_Items = other.m_Events.m_Items;
    m_Events.m_nUnused = other.m_Events.m_nUnused;
    m_Events.m_nCount = other.m_Events.m_nCount;
    m_iNextEvent = other.m_iNextEvent;
}

// 0x3789e0: takes off the delete handler that SetHoveredWidget put on the hovered widget for this block
CIndexedCaptureBlock::~CIndexedCaptureBlock()
{
    if (m_pHovered != nullptr) {
        EventHandlerClass *handler = new EventHandlerClass();
        handler->SetNull();
        handler->m_pObject = this;
        handler->m_pfnHandle1 = __CIndexedCaptureBlock_OnTargetDeleted;
        m_pHovered->m_OnDeleted -= handler;
    }
    m_Events.Clear();
}

// 0x337e24
CIndexedCaptureBlock &CIndexedCaptureBlock::operator=(const CIndexedCaptureBlock &other)
{
    m_pCapture = other.m_pCapture;
    m_pScrollH = other.m_pScrollH;
    m_pScrollV = other.m_pScrollV;
    m_pHovered = other.m_pHovered;
    m_LastEvent = other.m_LastEvent;
    m_Events.m_Items = other.m_Events.m_Items;
    m_Events.m_nCount = other.m_Events.m_nCount;
    m_iNextEvent = other.m_iNextEvent;
    return *this;
}

// 0x33a594
void CIndexedCaptureBlock::SetHoveredWidget(Widget *widget)
{
    if (m_pHovered != nullptr) {
        EventHandlerClass *handler = new EventHandlerClass();
        handler->SetNull();
        handler->m_pObject = this;
        handler->m_pfnHandle1 = __CIndexedCaptureBlock_OnTargetDeleted;
        m_pHovered->m_OnDeleted -= handler;
    }
    m_pHovered = widget;
    if (widget != nullptr) {
        EventHandlerClass *handler = new EventHandlerClass();
        handler->SetNull();
        handler->m_pObject = this;
        handler->m_pfnHandle1 = __CIndexedCaptureBlock_OnTargetDeleted;
        widget->m_OnDeleted += handler;
    }
}

// 0x2db788
void CIndexedCaptureBlock::OnTargetDeleted(void *widget)
{
    if (m_pHovered == widget) {
        m_pHovered = nullptr;
    }
}

// 0x2db79c
void CIndexedCaptureBlock::__CIndexedCaptureBlock_OnTargetDeleted(void *block, void *widget)
{
    if (((CIndexedCaptureBlock *)block)->m_pHovered == widget) {
        ((CIndexedCaptureBlock *)block)->m_pHovered = nullptr;
    }
}

// 0x378888: the first 32 are added, then each replaces the oldest
void CIndexedCaptureBlock::Push(short type, short x, short y, long long time)
{
    if (m_Events.m_nCount < 0x20) {
        _tIndexedEvent event;
        event.type = type;
        event.x = x;
        event.y = y;
        event.time = time;
        m_Events.Add(event);
    } else {
        _tIndexedEvent &event = m_Events[m_iNextEvent];
        event.type = type;
        event.time = time;
        event.x = x;
        event.y = y;
        m_iNextEvent = (m_iNextEvent + 1) % 0x20;
    }
}

// 0x2dbac0: the position of the event so many before the last; 0, 0 past the first
void CIndexedCaptureBlock::Last(int back, short *x, short *y)
{
    if (back < 0x20) {
        int index;
        bool found = true;
        if (m_Events.m_nCount < 0x20) {
            if (m_Events.m_nCount <= back) {
                found = false;
            }
            index = m_Events.m_nCount + ~back;
        } else {
            index = (m_iNextEvent - back) + 0x1f;
        }
        if (found) {
            _tIndexedEvent &event = m_Events[index % 0x20];
            *x = event.x;
            *y = event.y;
            return;
        }
    }
    *x = 0;
    *y = 0;
}

// ---------------------------------------------------------------- Desktop

// 0x2db744
Widget *Desktop::GetCapture()
{
    return m_pCapture;
}

// 0x389c40: open context menus close when something outside them takes the capture
void Desktop::SetCapture(Widget *widget)
{
    m_pCapture = widget;
    if (0 < m_ContextMenus.m_nCount && m_ContextMenus.Find(widget) == -1) {
        ShowContextMenu(false, false);
    }
}

// 0x2db7a0
Widget *Desktop::GetFocus()
{
    return m_pFocus;
}

// 0x35b3d4: the widget losing the focus is told by an event (even when the new one cannot take it); the desktop
// itself means none. A text cursor is shown while the focused widget edits text, in its text colour.
void Desktop::SetFocus(Widget *widget)
{
    if (widget == this) {
        widget = nullptr;
    }
    if (widget == m_pFocus) {
        return;
    }
    if (System::Kernel::Root::Events() != nullptr) {
        System::Events::EventDispatcher *events = System::Kernel::Root::Events();
        WidgetEvent *event = new WidgetEvent(m_pFocus, WidgetEvent::EVENT_LOST_FOCUS, 0);
        events->BroadcastEvent(event);
    }
    if (widget == nullptr || widget->CanReceiveFocus()) {
        m_pFocus = widget;
    }
    bool cursor;
    if (m_pFocus == nullptr) {
        cursor = m_bShowTextCursor;
    } else {
        m_cTextCursorColor = *m_pFocus->GetTxtColor();
        m_cTextCursorColor.a = 0;
        bool edits = m_pFocus->CanEditText();
        cursor = m_bShowTextCursor;
        if (edits) {
            if (!cursor) {
                m_bShowTextCursor = true;
            }
            return;
        }
    }
    if (cursor) {
        m_bShowTextCursor = false;
    }
}

// 0x2db7a8: the last one shown
Widget *Desktop::GetModalWidget()
{
    if (m_ModalWidgets.m_nCount != 0) {
        return m_ModalWidgets[m_ModalWidgets.m_nCount - 1];
    }
    return nullptr;
}

// 0x38a420: none closes the last one (it loses its parent). The one shown is made a child of the parent given (the
// desktop for none), always on top, in front, white, shown, modal and active, and gets the focus (unless it is the
// search widget).
void Desktop::ShowModal(Widget *widget, Widget *parent)
{
    Widget *shown = widget;
    ShowContextMenu(false, false);
    if (m_ModalWidgets.m_nCount != 0 && shown == nullptr) {
        Widget *last = m_ModalWidgets[m_ModalWidgets.m_nCount - 1];
        m_ModalWidgets.Pop();
        last->SetParent(nullptr);
    }
    if (shown != nullptr && (m_ModalWidgets.m_nCount == 0 || m_ModalWidgets[m_ModalWidgets.m_nCount - 1] != shown)) {
        m_ModalWidgets.Add(shown);
    }
    if (m_ModalWidgets.m_nCount != 0) {
        Widget *top = m_ModalWidgets[m_ModalWidgets.m_nCount - 1];
        if (parent == nullptr) {
            parent = this;
        }
        top->m_Bits.m_Bytes[0] = (unsigned char)(top->m_Bits.m_Bytes[0] | 8);
        top->SetParent(parent);
        top->BringToFront();
        top->SetColor(NamcoWorksApi::Types::Color::WHITE);
        top->Show(true);
        top->SetModal(true);
        top->Activate();
        if (top != m_pSearchWidget) {
            SetFocus(top);
        }
    }
}

// 0x389a78: opens the capture's context menu (when none is open), or a submenu of the last (replacing the second
// one), kept on the desktop; closing pops them all. A menu that would leave the desktop opens the other way, and one
// above it opens 4 pixels down.
bool Desktop::ShowContextMenu(bool show, bool submenu)
{
    if (!show) {
        if (m_ContextMenus.m_nCount < 1) {
            return false;
        }
        do {
            m_ContextMenus.Pop();
        } while (m_ContextMenus.m_nCount != 0);
        return true;
    }
    if (!submenu && (m_pCapture == nullptr || m_pCapture->GetContextMenu() == nullptr || m_ContextMenus.m_nCount != 0)) {
        return false;
    }
    Widget *menu = m_pCapture->GetContextMenu();
    menu->SetAppearance(m_pAppearance);
    menu->Show(false);
    int x = m_iCursorX;
    int y = m_iCursorY;
    if (submenu && m_ContextMenus.m_nCount == 2) {
        m_ContextMenus.Pop();
    }
    if (m_ContextMenus.m_nCount != 0) {
        nwRectT<int> last = m_ContextMenus[m_ContextMenus.m_nCount - 1]->GetLayout(nullptr);
        x = last.right - 8;
    }
    nwRectT<int> size;
    size.bottom = 0;
    size.right = 0;
    size.top = 0;
    size.left = 0;
    int right = m_Layout.right;
    int left = m_Layout.left;
    int top = m_Layout.top;
    int bottom = m_Layout.bottom;
    menu->ComputeSize(size);
    int menuX = x - (size.right - size.left);
    if (x + (size.right - size.left) <= right - left) {
        menuX = x;
    }
    int menuY = y - (size.bottom - size.top);
    if (y + (size.bottom - size.top) <= bottom - top) {
        menuY = y;
    }
    if (menuY < 0) {
        menuY = 4;
    }
    menu->SetPosition(menuX, menuY);
    menu->Show(true);
    m_ContextMenus.Add(menu);
    SetCapture(menu);
    return true;
}

// 0x2db9c0
Widget *Desktop::GetFullScreen()
{
    return m_pFullScreen;
}

// 0x348de4: takes the widget out of the waiting list, and drops its picture, render context and entry once drawn
void Desktop::RemovePrerenderedItem(Widget *widget)
{
    Widget *item = widget;
    while (m_PrerenderQueue.Find(item) > -1) {
        m_PrerenderQueue.Remove(item);
    }
    if (item->m_pPrerendered == nullptr) {
        return;
    }
    int index = m_PrerenderedWidgets.Find(item);
    if (index < 0) {
        return;
    }
    System::Rendering::RenderContext *context = m_PrerenderContexts[index];
    int image = m_PrerenderImages.Find(item->m_pPrerendered);
    if (image > -1) {
        m_PrerenderImages.RemoveAt(image, 1);
    }
    m_PrerenderContexts.Remove(context);
    m_PrerenderedWidgets.Remove(item);
    if (context != nullptr) {
        delete context;
    }
}

// 0x3b0340: a deleted widget stops being the focus, the capture, the modal widget and any finger's widget. Asking
// for the hovered widget makes the first finger's block when there is none.
void Desktop::NotifyDestroy(Widget *widget)
{
    if (widget == GetHoveredWidget()) {
        SetHoveredWidget(this);
    }
    if (widget->HasFocus()) {
        SetFocus(nullptr);
    }
    if (widget->HasCapture()) {
        SetCapture(nullptr);
    }
    if (widget->m_bModal && widget == GetModalWidget()) {
        ShowModal(nullptr, nullptr);
    }
    for (int i = 0; i < m_CaptureBlocks.m_nCount; i++) {
        if (m_CaptureBlocks[i].m_pCapture == widget) {
            m_CaptureBlocks[i].m_pCapture = nullptr;
        }
        if (m_CaptureBlocks[i].m_pScrollH == widget) {
            m_CaptureBlocks[i].m_pScrollH = nullptr;
        }
        if (m_CaptureBlocks[i].m_pScrollV == widget) {
            m_CaptureBlocks[i].m_pScrollV = nullptr;
        }
        if (m_CaptureBlocks[i].m_pHovered == widget) {
            m_CaptureBlocks[i].m_pHovered = nullptr;
        }
    }
}

// 0x3b0320
Widget *Desktop::GetHoveredWidget()
{
    return createAtIndex(0)->m_pHovered;
}

// 0x2dbabc: does nothing
void Desktop::SetHoveredWidget(Widget *)
{
}

// 0x3aff28: adds empty blocks up to the index. The vector grows the way the game's does (doubling), as a block that is
// moved keeps its hovered widget without its delete handler.
CIndexedCaptureBlock *Desktop::createAtIndex(unsigned int index)
{
    int count = m_CaptureBlocks.m_nCount;
    while (count <= (int)index) {
        CIndexedCaptureBlock block;
        std::vector<CIndexedCaptureBlock> &items = m_CaptureBlocks.m_Items;
        if (items.size() == items.capacity() && (unsigned long long)(long long)m_CaptureBlocks.m_nCount >= items.size()) {
            size_t size = items.size();
            items.reserve(size + (size > 1 ? size : 1));
        }
        m_CaptureBlocks.Add(block);
        count = count + 1;
    }
    return &m_CaptureBlocks[(int)index];
}

// 0x3b5c14: grey on white, the desktop's own appearance, a 400 ms timer for the text cursor, and the arrow cursor.
// Only the keys held are cleared.
Desktop::Desktop(const char *name) : Widget(name)
{
    // not set by the game (whatever operator new left): 0 here
    m_bPaintChildren = false;
    m_b66c = false;
    for (int key = 0; key != 0x100; key++) {
        m_bKeyPressed[key] = false;
        m_bKeyReleased[key] = false;
    }
    m_iScrollLock = 0;
    m_iCursorY = 0;
    m_iCursorX = 0;
    m_FullScreenLayout.bottom = 0;
    m_FullScreenLayout.right = 0;
    m_FullScreenLayout.top = 0;
    m_FullScreenLayout.left = 0;
    m_iLastTapY = 0;
    m_iLastTapX = 0;
    m_pInstance = this;
    SetBkgColor(Color::WHITE * 0.4f);
    SetTxtColor(Color::WHITE * 0.7f);
    m_pCapture = nullptr;
    m_pFocus = nullptr;
    m_bCanReceiveFocus = true;
    m_i668 = 0;
    System::Importers::ImageImporter::Init();
    m_pTimer = new Standard::Timer(0, this, 400);
    m_iScrollSpeedX = 1;
    m_iScrollSpeedY = 1;
    m_nScrollTime = 0;
    m_nScrollWeight = 0;
    m_nLastTapTime = 0;
    m_bLongPressDone = true;
    m_bShowTextCursor = false;
    m_pSearchWidget = nullptr;
    m_pMessageBox = nullptr;
    m_pActiveWindow = nullptr;
    m_pFullScreen = nullptr;
    LoadDefaults();
    for (int key = 0; key != 0x100; key++) {
        m_bKeyState[key] = false;
    }
    SetCursor(5);
    m_pWallpaper = nullptr;
    m_iTouchStartX = 0;
    m_iTouchStartY = 0;
    Root::AddObserver(OnContextDestroyed, 2);
}

// 0x3b5edc
void *Desktop::InstantiateClass()
{
    return new Desktop("Desktop");
}

// 0x2b35c8
ClassDesc *Desktop::GetCD()
{
    return CD;
}

// 0x363388
bool Desktop::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355958
bool Desktop::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b5be4
Desktop::~Desktop()
{
    if (m_pWallpaper != nullptr) {
        delete m_pWallpaper;
        m_pWallpaper = nullptr;
    }
    m_pInstance = nullptr;
    if (m_pSearchWidget != nullptr) {
        delete m_pSearchWidget;
        m_pSearchWidget = nullptr;
    }
    if (m_pTimer != nullptr) {
        delete m_pTimer;
        m_pTimer = nullptr;
    }
    if (m_pAppearance != nullptr) {
        delete m_pAppearance;
        m_pAppearance = nullptr;
    }
    if (m_pMessageBox != nullptr) {
        delete m_pMessageBox;
        m_pMessageBox = nullptr;
    }
}

// 0x327e08
String Desktop::GetDescription()
{
    return String("GRIN Desktop");
}

// 0x39a10c: the standard appearance, and its first font for the desktop
void Desktop::LoadDefaults()
{
    m_pAppearance = new Appearance(this);
    m_pAppearance->InitLayers(String(""));
    SetFont(m_pAppearance->GetFont(0));
}

// 0x3b00b8: the screen's size; the first finger starts in the middle, and the raster scale goes back to 1
void Desktop::Show(bool show)
{
    Widget::Show(show);
    m_Layout.right = DeviceProfile::m_nScreenWidth;
    m_Layout.left = 0;
    m_Layout.bottom = DeviceProfile::m_nScreenHeight;
    m_Layout.top = 0;
    CIndexedCaptureBlock *block = createAtIndex(0);
    block->m_LastEvent.m_iX = (short)((m_Layout.right - m_Layout.left) / 2);
    block->m_LastEvent.m_iY = (short)((m_Layout.bottom - m_Layout.top) / 2);
    if (Renderer::m_pKernelModuleInst == nullptr) {
        return;
    }
    Renderer::m_pKernelModuleInst->SetRasterScale(1.0f, 1.0f);
}

// 0x395e10: an image layer, blended, named after the image
void Desktop::SetWallpaper(char *name)
{
    if (m_pWallpaper == nullptr) {
        m_pWallpaper = new Layers::ImageLayer();
        m_pWallpaper->SetBlendingMode(1);
    }
    m_pWallpaper->SetName(name);
}

// 0x3698e8: every running process is told, from a copy of the list
void Desktop::OnRotate()
{
    Array<System::Kernel::KernelProcess *> processes = *Root::GetRunningProcesses();
    for (int i = 0; i < processes.m_nCount; i++) {
        processes[i]->OnRotate();
    }
}

// 0x3b5628: the input first; a modal widget hidden is closed. The timer blinks the text cursor, and a press held for
// a second sends the pressed widget a long press (in its coordinates). A desktop windows menu item activates its
// window.
int Desktop::OnUpdate(long long ticks)
{
    SetCursor(0);
    TranslateInputEvents();
    ProcessSystemKeys();
    if (m_ModalWidgets.m_nCount != 0 && !m_ModalWidgets[m_ModalWidgets.m_nCount - 1]->IsVisible()) {
        ShowModal(nullptr, nullptr);
    }
    UpdateContextMenus(ticks);
    m_b66c = false;
    m_i668 = 0;
    EventDispatcher *events = Root::Events();
    Standard::TimerEvent *timer = (Standard::TimerEvent *)events->GetEvent(Standard::TimerEvent::CD, this);
    if (timer != nullptr && timer->IsFrom(m_pTimer)) {
        if (m_cTextCursorColor.a == 0) {
            m_cTextCursorColor.a = 0xa0;
        } else {
            m_cTextCursorColor.a = 0;
        }
    }
    if (!m_bLongPressDone && 1000 < HighResTimer::GetClockValue(false) - m_nLastTapTime) {
        TouchOutputEvent event = createAtIndex(0)->m_LastEvent;
        if (createAtIndex(0)->m_pCapture != nullptr) {
            event.m_eType = 0xb;
            nwRectT<int> layout = createAtIndex(0)->m_pCapture->GetAbsoluteLayout();
            event.Offset((short)-layout.left, (short)-layout.top);
            Widget *capture = createAtIndex(0)->m_pCapture;
            capture->OnTouch(&event);
            m_bLongPressDone = true;
        }
    }
    events = Root::Events();
    for (WidgetEvent *event = (WidgetEvent *)events->GetFirstEvent(WidgetEvent::CD); event != nullptr;
         event = (WidgetEvent *)events->GetNextEvent(event, WidgetEvent::CD)) {
        Widget *menu = GetContextMenu();
        if (menu != nullptr && menu->GetSiblings().m_nCount != 0 &&
            WidgetEvent::IsSelected(event, (Widget *)menu->GetSiblings()[0])) {
            nwUID *uid = (nwUID *)event->m_pParam2;
            if (uid->HasPrefix("ID_DESKTOP_WINDOWS")) {
                Standard::SelectableList::SelectableItem *item = ((Standard::SelectableList *)event->m_pSender)->GetItem(*uid);
                Widget *window = (Widget *)item->m_pData;
                window->Show(true);
                window->Activate();
            }
        }
        events = Root::Events();
    }
    events = Root::Events();
    GenericEvent *signal = events->GetFirstEvent(System::Kernel::KernelSignal::CD);
    if (signal != nullptr && ((System::Kernel::KernelSignal *)signal)->m_iSignal == 1) {
        _nwKrnOutPrintfI("Signal Suspend \n");
    }
    return 0;
}

// 0x3b51f4: each touch in desktop pixels (the raster scale undone) goes to the gestures and the widgets, and is kept
// as its finger's last event. Keys, the trackball and the accelerometer go to the focused widget, or the nearest of
// its parents that takes them and wants them. Without touches the first finger's last position is kept.
void Desktop::TranslateInputEvents()
{
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    if (renderer == nullptr) {
        return;
    }
    EventDispatcher *events = Root::Events();
    GenericEvent *next = events->GetFirstEvent(TouchInputEvent::CD);
    m_TouchCoords.Resize(0);
    while (next != nullptr) {
        TouchInputEvent *input = (TouchInputEvent *)next;
        float sx, sy;
        renderer->GetRasterScale(sx, sy);
        CIndexedCaptureBlock *block = createAtIndex((int)input->m_iIndex);
        next = Root::Events()->GetNextEvent(input, TouchInputEvent::CD);
        input->SetStatusFlag(GenericEvent::STATUS_HANDLED, false);
        int coord = ToInt((float)(int)input->m_iX / sx);
        m_TouchCoords.Add(coord);
        coord = ToInt((float)(int)input->m_iY / sy);
        m_TouchCoords.Add(coord);
        TouchOutputEvent event;
        event.m_eType = input->m_iType;
        short x = (short)ToInt((float)(int)input->m_iX / sx);
        short y = (short)ToInt((float)(int)input->m_iY / sy);
        event.m_iX = x;
        event.m_iY = y;
        event.m_iIndex = input->m_iIndex;
        m_iCursorX = (int)x;
        m_iCursorY = (int)y;
        ProcessGestures(event, input, (TouchInputEvent *)next);
        TranslateTouches(event);
        if (event.m_eType != -1) {
            block->m_LastEvent = event;
            block->Push(input->m_iType, (short)ToInt((float)(int)input->m_iX / sx),
                        (short)ToInt((float)(int)input->m_iY / sy), input->m_nTime);
        }
    }
    events = Root::Events();
    for (GenericEvent *e = events->GetFirstEvent(KeyEvent::CD); e != nullptr; e = events->GetNextEvent(e, KeyEvent::CD)) {
        KeyEvent *key = (KeyEvent *)e;
        Container *item = GetFocus();
        while (item != nullptr) {
            Features::SupportsKeyInput *input = (Features::SupportsKeyInput *)(void *)item->DynamicCast(Features::SupportsKeyInput::CD);
            if (input != nullptr && input->OnKeyInput(key->m_iKey, key->m_iCharacter, key->m_bPressed)) {
                break;
            }
            item = item->GetParent();
        }
        events = Root::Events();
    }
    events = Root::Events();
    for (GenericEvent *e = events->GetFirstEvent(TrackBallEvent::CD); e != nullptr; e = events->GetNextEvent(e, TrackBallEvent::CD)) {
        TrackBallEvent *ball = (TrackBallEvent *)e;
        Container *item = GetFocus();
        while (item != nullptr) {
            Features::SupportsTrackBallInput *input = (Features::SupportsTrackBallInput *)(void *)item->DynamicCast(Features::SupportsTrackBallInput::CD);
            if (input != nullptr && input->OnTrackballEvent(ball->m_bPressed, ball->m_fX, ball->m_fY)) {
                break;
            }
            item = item->GetParent();
        }
        events = Root::Events();
    }
    events = Root::Events();
    for (GenericEvent *e = events->GetFirstEvent(AccelerometerEvent::CD); e != nullptr; e = events->GetNextEvent(e, AccelerometerEvent::CD)) {
        AccelerometerEvent *accel = (AccelerometerEvent *)e;
        Container *item = GetFocus();
        while (item != nullptr) {
            Features::SupportsAccelerometerInput *input = (Features::SupportsAccelerometerInput *)(void *)item->DynamicCast(Features::SupportsAccelerometerInput::CD);
            if (input != nullptr && input->OnAccelerometerEvent(accel->m_fX, accel->m_fY, accel->m_fZ)) {
                break;
            }
            item = item->GetParent();
        }
        events = Root::Events();
    }
    if (m_TouchCoords.m_nCount == 0) {
        int coord = (int)createAtIndex(0)->m_LastEvent.m_iX;
        m_TouchCoords.Add(coord);
        coord = (int)createAtIndex(0)->m_LastEvent.m_iY;
        m_TouchCoords.Add(coord);
    }
}

// 0x3b0158: a first finger's press within 300 ms and 9 pixels of the last is a double tap (7). Type 10 keeps its x
// times 15 and takes the finger's last position; a first finger's move of under 6 pixels is dropped (-1). Anything
// but a press (and dropped moves) ends the wait for a long press. The next touch is given, and not used.
void Desktop::ProcessGestures(TouchOutputEvent &event, TouchInputEvent *input, TouchInputEvent *)
{
    if (event.m_iIndex == 0 && event.m_eType == 0) {
        long long now = HighResTimer::GetClockValue(false);
        if (now - m_nLastTapTime < 300 && isDoubleTapProximity(&event) != 0) {
            event.m_eType = 7;
        }
        m_nLastTapTime = now;
        short y = event.m_iY;
        m_iLastTapX = (int)event.m_iX;
        m_iLastTapY = (int)y;
    }
    CIndexedCaptureBlock *block = createAtIndex((int)input->m_iIndex);
    short lastX, lastY;
    block->Last(0, &lastX, &lastY);
    if (event.m_eType == 10) {
        event.m_iFieldA = (short)(event.m_iX * 0xf);
        event.m_iX = lastX;
        event.m_iY = lastY;
    } else if (event.m_eType == 2 && input->m_iIndex == 0) {
        event.m_iLastX = lastX;
        event.m_iLastY = lastY;
        if (fabs((double)((int)event.m_iX - (int)lastX)) < 6.0 && fabs((double)((int)event.m_iY - (int)lastY)) < 6.0) {
            event.m_eType = -1;
        }
    }
    bool done = false;
    if (event.m_eType != 0) {
        if (event.m_eType == -1) {
            return;
        }
        done = true;
    }
    m_bLongPressDone = done;
}

// 0x3b51c0
void Desktop::TranslateTouches(TouchOutputEvent &event)
{
    TranslateTouches(createAtIndex((int)event.m_iIndex), event);
}

// 0x389c90: a finger let go (or off the screen) ends the scrolling it started with a flick at the averaged speed,
// bouncing back what is past its end, and is sent to the widget it pressed (6, lost, when it is let go outside it,
// with the widget under it told of the drop). Otherwise the widgets under it are told it left and entered, a press
// takes the capture and the focus, and finds the scrolling parents for the first finger; the capture gets the touch,
// and a drag that the capture leaves scrolls those parents (in the direction first moved), the pressed widget then
// losing it.
void Desktop::TranslateTouches(CIndexedCaptureBlock *block, TouchOutputEvent &event)
{
    Widget *root = this;
    if (m_ModalWidgets.m_nCount != 0) {
        root = m_ModalWidgets[m_ModalWidgets.m_nCount - 1];
    }
    int x = (int)event.m_iX;
    int y = (int)event.m_iY;
    Widget *widget = GetWidgetAtPoint(x, y, root);
    if ((widget == nullptr && (x < 0 || DeviceProfile::m_nScreenWidth <= x || y < 0 || DeviceProfile::m_nScreenHeight <= y)) ||
        event.m_eType == 1) {
        if (block->m_LastEvent.m_eType == 7) {
            return;
        }
        if (block->m_pScrollH != nullptr || block->m_pScrollV != nullptr) {
            int dx = abs((int)event.m_iX - m_iTouchStartX);
            int moved = (int)event.m_iY - m_iTouchStartY;
            int dy = abs(moved);
            if (moved < 0 && 0 < m_iScrollSpeedY) {
                m_iScrollSpeedY = -m_iScrollSpeedY;
            }
            bool handled = false;
            if (5 < dy || 5 < dx) {
                TouchOutputEvent flick;
                flick.m_eType = 0xd;
                if (1 < abs(dx - dy)) {
                    m_iScrollLock = dx <= dy ? 2 : 1;
                }
                Widget *scroll = block->m_pScrollH;
                if (scroll != nullptr && (m_iScrollLock & 1) != 0) {
                    flick.m_iX = (short)m_iScrollSpeedX;
                    handled = TouchWidget(scroll, &flick);
                }
                if (block->m_pScrollV != nullptr && ((unsigned int)m_iScrollLock >> 1 & 1) != 0) {
                    flick.m_iY = (short)m_iScrollSpeedY;
                    handled = TouchWidget(block->m_pScrollV, &flick) | handled;
                }
            }
            if (block->m_pScrollV != nullptr && 0 < block->m_pScrollV->GetScrollOffsetY()) {
                TouchOutputEvent bounce;
                bounce.m_eType = 0xf;
                if (block->m_pScrollV != nullptr && ((unsigned int)m_iScrollLock >> 1 & 1) != 0) {
                    handled = TouchWidget(block->m_pScrollV, &bounce) | handled;
                }
            }
            if (block->m_pScrollH != nullptr && 0 < block->m_pScrollH->GetScrollOffsetX()) {
                TouchOutputEvent bounce;
                bounce.m_eType = 0xf;
                if (block->m_pScrollH != nullptr && (m_iScrollLock & 1) != 0) {
                    handled = TouchWidget(block->m_pScrollH, &bounce);
                }
            }
            if (handled) {
                return;
            }
        }
        if (block->m_pCapture == nullptr) {
            return;
        }
        nwRectT<int> layout = block->m_pCapture->GetAbsoluteLayout();
        short ey = event.m_iY;
        short ex = event.m_iX;
        int py = (int)ey;
        if (!layout.Contains((int)ex, py)) {
            event.m_eType = 6;
            int px = (int)ex;
            py = (int)ey;
            Widget *under = GetWidgetAtPoint(px, py, nullptr);
            if (under != nullptr) {
                under->OnWidgetDropped(block->m_pCapture);
            }
        }
        short left = (short)layout.left;
        short top = (short)layout.top;
        event.Offset((short)-left, (short)-top);
        TouchWidget(block->m_pCapture, &event);
        if (block->m_pHovered != block->m_pCapture) {
            TouchWidget(block->m_pHovered, &event);
        }
        event.Offset(left, top);
        if (event.m_eType != 6) {
            return;
        }
        block->m_pCapture = nullptr;
        SetCapture(nullptr);
        return;
    }
    Widget *hovered = block->m_pHovered;
    if (widget != hovered) {
        TouchOutputEvent crossing = event;
        if (hovered != nullptr) {
            crossing.m_eType = 0x15;
            TouchWidget(hovered, &crossing);
        }
        if (widget != nullptr) {
            crossing.m_eType = 0x14;
            TouchWidget(widget, &crossing);
        }
    }
    if (event.m_eType == 0) {
        m_iTouchStartX = (int)event.m_iX;
        m_iTouchStartY = (int)event.m_iY;
        m_iScrollSpeedX = 1;
        m_iScrollSpeedY = 1;
        long long now = HighResTimer::GetClockValue(false);
        m_nScrollWeight = 0;
        m_nScrollTime = now;
    } else if (event.m_eType == 2 && (hovered = block->m_pHovered, widget != nullptr && hovered != widget) && hovered != nullptr) {
        if (hovered == block->m_pCapture) {
            exitTouch(hovered, event);
            enterFly(widget, event);
        } else if (block->m_pCapture == widget) {
            enterTouch(widget, event);
            exitFly(block->m_pHovered, event);
        } else {
            exitFly(hovered, event);
            enterFly(widget, event);
        }
    }
    if (event.m_eType == 0xb || event.m_eType == 0) {
        SetCapture(widget);
        SetFocus(widget);
        if (widget != nullptr) {
            widget->Activate();
        }
        block->m_pCapture = widget;
        if ((event.m_eType == 0xb || event.m_eType == 0) && event.m_iIndex == 0) {
            block->m_pScrollH = GetScrollableParentH(widget);
            Widget *scrollV = GetScrollableParentV(widget);
            block->m_pScrollV = scrollV;
            m_iScrollLock = block->m_pScrollH != scrollV ? 0 : 3;
            if (block->m_pScrollH != nullptr) {
                TouchOutputEvent stop;
                stop.m_eType = 0xe;
                TouchWidget(block->m_pScrollH, &stop);
            }
            if (block->m_pScrollV != nullptr) {
                TouchOutputEvent stop;
                stop.m_eType = 0xe;
                TouchWidget(block->m_pScrollV, &stop);
            }
        }
    }
    if (!OnTouchContextMenus(&event)) {
        if (GetCapture() != nullptr) {
            nwRectT<int> layout = GetCapture()->GetAbsoluteLayout();
            short left = (short)layout.left;
            short top = (short)layout.top;
            event.Offset((short)-left, (short)-top);
            bool handled = TouchWidget(GetCapture(), &event);
            event.Offset(left, top);
            if (handled) {
                block->SetHoveredWidget(widget);
                return;
            }
        }
        if (event.m_eType == 2 && (block->m_pScrollH != nullptr || block->m_pScrollV != nullptr)) {
            long long weight = m_nScrollWeight;
            long long elapsed = (HighResTimer::GetClockValue(false) - m_nScrollTime) + 1;
            long long total = weight + elapsed;
            int speed = 0;
            if (total != 0) {
                speed = (int)((weight * (long long)((int)event.m_iX - (int)event.m_iLastX) + elapsed * (long long)m_iScrollSpeedX) / total);
            }
            m_iScrollSpeedX = speed;
            speed = 0;
            if (total != 0) {
                speed = (int)((weight * (long long)((int)event.m_iY - (int)event.m_iLastY) + elapsed * (long long)m_iScrollSpeedY) / total);
            }
            m_iScrollSpeedY = speed;
            long long now = HighResTimer::GetClockValue(false);
            m_nScrollWeight = elapsed;
            m_nScrollTime = now;
            if (event.m_eType == 10) {
                event.m_iLastX = 0;
                event.m_iX = 0;
                event.m_iLastY = 0;
                event.m_iY = event.m_iFieldA;
            }
            event.m_eType = 0xc;
            if (m_iScrollLock == 0) {
                int ddx = abs((int)event.m_iX - (int)event.m_iLastX);
                int ddy = abs((int)event.m_iY - (int)event.m_iLastY);
                if (1 < abs(ddx - ddy)) {
                    m_iScrollLock = ddx <= ddy ? 2 : 1;
                }
            }
            bool scrolled = false;
            if (block->m_pScrollH != nullptr && (m_iScrollLock & 1) != 0) {
                scrolled = block->m_pScrollH->OnTouch(&event);
            }
            if (((block->m_pScrollV != nullptr && ((unsigned int)m_iScrollLock >> 1 & 1) != 0 && block->m_pScrollV->OnTouch(&event)) ||
                 scrolled) && block->m_pCapture != nullptr) {
                TouchOutputEvent lost = event;
                lost.m_eType = 6;
                TouchWidget(block->m_pCapture, &lost);
            }
        }
    }
    block->SetHoveredWidget(widget);
}

// 0x319b24: up the parents (in their coordinates) until one takes it; only multi-touch widgets take other fingers
bool Desktop::TouchWidget(Widget *widget, TouchOutputEvent *event)
{
    if (widget == nullptr) {
        return false;
    }
    if (event->m_iIndex != 0 && !widget->IsMultiTouchEnable()) {
        _nwKrnOutPrintfI("Skip Single Touch WEvt [index %u]\n", (long long)event->m_iIndex);
        return false;
    }
    do {
        if (widget->OnTouch(event)) {
            break;
        }
        nwRectT<int> layout = widget->GetLayout(nullptr);
        widget = (Widget *)widget->GetParent();
        event->Offset((short)layout.left, (short)layout.top);
    } while (widget != nullptr);
    return widget != nullptr;
}

// 0x319bdc: a copy, as 0x2b
void Desktop::enterTouch(Widget *widget, TouchOutputEvent &event)
{
    TouchOutputEvent copy = event;
    copy.m_eType = 0x2b;
    TouchWidget(widget, &copy);
}

// 0x319c18: a copy, as 0x2a
void Desktop::exitTouch(Widget *widget, TouchOutputEvent &event)
{
    TouchOutputEvent copy = event;
    copy.m_eType = 0x2a;
    TouchWidget(widget, &copy);
}

// 0x319c54: a copy, as 0x3f
void Desktop::enterFly(Widget *widget, TouchOutputEvent &event)
{
    TouchOutputEvent copy = event;
    copy.m_eType = 0x3f;
    TouchWidget(widget, &copy);
}

// 0x319c90: a copy, as 0x3e
void Desktop::exitFly(Widget *widget, TouchOutputEvent &event)
{
    TouchOutputEvent copy = event;
    copy.m_eType = 0x3e;
    TouchWidget(widget, &copy);
}

// 0x2db74c: within 9 pixels of the last tap both ways
int Desktop::isDoubleTapProximity(TouchOutputEvent *event)
{
    bool close = false;
    if ((unsigned int)((m_iLastTapX - (int)event->m_iX) + 9) < 0x13) {
        close = (unsigned int)((m_iLastTapY - (int)event->m_iY) + 9) < 0x13;
    }
    return close;
}

// 0x38ab7c: the same as Widget::OnTouch
bool Desktop::OnTouch(TouchOutputEvent *event)
{
    int dx = (int)event->m_iX - (int)event->m_iLastX;
    int dy = (int)event->m_iY - (int)event->m_iLastY;
    if (event->m_eType == 0xb) {
        m_OnContextMenu.DoHandle();
        m_pInstance->ShowContextMenu(false, false);
        m_pInstance->ShowContextMenu(true, false);
        return true;
    }
    bool scrollable = IsScrollable((ScrollDirection_t)3);
    if (scrollable) {
        short type = event->m_eType;
        if (type == 0xc) {
            ScrollManual((float)dx, (float)dy, false);
            return scrollable;
        }
        if (type == 0xd) {
            ScrollInertial((float)(int)event->m_iX, (float)(int)event->m_iY);
            return scrollable;
        }
        if (type == 0xe) {
            StopScrolling();
            return scrollable;
        }
        if (type == 0xf) {
            ScrollBounceBack();
            return scrollable;
        }
    }
    if (0.0 < fabs((double)dx) || 0.0 < fabs((double)dy)) {
        if (event->m_eType == 2 && this != m_pInstance->GetFullScreen() && (m_Bits.m_Bytes[0] & 5) != 0) {
            m_Layout.Offset(dx, dy);
            return true;
        }
    } else if ((m_Bits.m_Bytes[0] & 5) != 0) {
        return event->m_eType == 0;
    }
    return false;
}

// 0x2db904
Widget *Desktop::GetActiveWindow()
{
    return m_pActiveWindow;
}

// 0x2db89c: the windows (not the desktop) redraw
void Desktop::SetActiveWindow(Widget *widget)
{
    Widget *active = m_pActiveWindow;
    if (widget != active) {
        if (active != nullptr && active != this) {
            active->InvalidatePixels();
        }
        m_pActiveWindow = widget;
        if (widget != nullptr && widget != this) {
            widget->InvalidatePixels();
        }
    }
}

// 0x2db90c
void Desktop::UpdateContextMenus(long long ticks)
{
    for (int i = 0; i < m_ContextMenus.m_nCount; i++) {
        m_ContextMenus[i]->Update(ticks);
    }
}

// 0x2db960: the first that takes it
bool Desktop::OnTouchContextMenus(TouchOutputEvent *event)
{
    for (int i = 0; i < m_ContextMenus.m_nCount; i++) {
        if (m_ContextMenus[i]->OnTouch(event)) {
            return true;
        }
    }
    return false;
}

// 0x2f5378: in the desktop's font size
void Desktop::PaintContextMenus(Renderer *renderer, Appearance *appearance)
{
    for (int i = 0; i < m_ContextMenus.m_nCount; i++) {
        Widget *menu = m_ContextMenus[i];
        int size = (int)m_iFontSize;
        menu->SetFontSize(size);
        m_ContextMenus[i]->Paint(renderer, appearance);
    }
}

// 0x2db9cc
Widget *Desktop::GetScrollableParentH(Widget *widget)
{
    if (widget != nullptr) {
        bool scrollable = widget->IsScrollable((ScrollDirection_t)1);
        while (!scrollable && (widget = (Widget *)widget->GetParent()) != nullptr) {
            scrollable = widget->IsScrollable((ScrollDirection_t)1);
        }
    }
    return widget;
}

// 0x2dba44
Widget *Desktop::GetScrollableParentV(Widget *widget)
{
    if (widget != nullptr) {
        bool scrollable = widget->IsScrollable((ScrollDirection_t)2);
        while (!scrollable && (widget = (Widget *)widget->GetParent()) != nullptr) {
            scrollable = widget->IsScrollable((ScrollDirection_t)2);
        }
    }
    return widget;
}

// 0x341ba8: the visible, enabled widgets taking input under the point, from the root (the desktop for none) down to
// the front-most; on the desktop an open context menu comes first (the last opened that is hit), and owned widgets
// are tried after the children
void Desktop::GetWidgetListAtPoint(const int &x, const int &y, Array<Widget *> &list, Widget *root)
{
    Widget *start = this;
    if (root != nullptr) {
        start = root;
    }
    if (!start->m_bVisible || start->m_bEnabled.m_iValue == 0 || !start->m_bReceiveInput) {
        return;
    }
    Widget *found = start;
    if (start == this) {
        int count = m_ContextMenus.m_nCount;
        for (int i = count - 1; -1 < i; i--) {
            if (m_ContextMenus[i]->PerformHitTest(x, y)) {
                found = m_ContextMenus[i];
                list.Add(found);
                break;
            }
        }
    }
    if (found != start) {
        return;
    }
    if (found->PerformHitTest(x, y)) {
        list.Add(start);
        nwRectT<int> client = start->GetClientRect();
        nwRectT<int> layout = start->GetLayout(nullptr);
        int offsetX = layout.left + client.left;
        layout = start->GetLayout(nullptr);
        int childX = x - offsetX;
        int childY = y - (layout.top + client.top);
        int count = start->m_Children.m_nCount;
        for (int i = count - 1; -1 < i; i--) {
            Container *child = start->m_Children[i];
            if (child->IsKindOf(Widget::CD)) {
                int before = list.m_nCount;
                GetWidgetListAtPoint(childX, childY, list, (Widget *)start->m_Children[i]);
                if (list.m_nCount != before) {
                    break;
                }
            }
        }
    }
    int count = start->m_Siblings.m_nCount;
    for (int i = count - 1; -1 < i; i--) {
        Container *owned = start->m_Siblings[i];
        if (owned->IsKindOf(Widget::CD)) {
            int before = list.m_nCount;
            GetWidgetListAtPoint(x, y, list, (Widget *)start->m_Siblings[i]);
            if (list.m_nCount != before) {
                return;
            }
        }
    }
}

// 0x341e40: the front-most
Widget *Desktop::GetWidgetAtPoint(const int &x, const int &y, Widget *root)
{
    Array<Widget *> list;
    GetWidgetListAtPoint(x, y, list, root);
    Widget *widget = nullptr;
    if (0 < list.m_nCount) {
        widget = list[list.m_nCount - 1];
    }
    return widget;
}

// 0x3197c0: the last touch, in the widget's coordinates when one is given
void Desktop::GetCursorCoords(int &x, int &y, Widget *widget)
{
    x = m_iCursorX;
    y = m_iCursorY;
    if (widget != nullptr) {
        nwRectT<int> layout = widget->GetAbsoluteLayout();
        x = x - layout.left;
        y = y - layout.top;
    }
}

// 0x3b029c: the first finger's last position, in the widget's coordinates when one is given
void Desktop::GetTouchCoords(int &x, int &y, Widget *widget)
{
    x = (int)createAtIndex(0)->m_LastEvent.m_iX;
    y = (int)createAtIndex(0)->m_LastEvent.m_iY;
    if (widget != nullptr) {
        nwRectT<int> layout = widget->GetAbsoluteLayout();
        x = x - layout.left;
        y = y - layout.top;
    }
}

// 0x38a708: the last one closes as ShowModal does; one before it is taken out (the game pops the list once for each
// one moved down)
void Desktop::RemoveFromModalList(Widget *widget, Widget *parent)
{
    for (int i = 0; i < m_ModalWidgets.m_nCount; i++) {
        if (widget == m_ModalWidgets[i]) {
            if (m_ModalWidgets.m_nCount - 1 <= i) {
                ShowModal(nullptr, parent);
                return;
            }
            int j = i;
            int slot = i;
            while (j = j + 1, j < m_ModalWidgets.m_nCount) {
                m_ModalWidgets[slot] = m_ModalWidgets[slot + 1];
                slot = slot + 1;
                m_ModalWidgets.Pop();
            }
        }
    }
}

// 0x38d374: the widget (and its parents up to the desktop) grows by what the desktop is larger than it, keeping its
// layout to go back to. The widget before goes back: the game shrinks the widget given (and its parents) by what that
// one grew, and moves the top one to where it was
void Desktop::SetFullScreen(Widget *widget, bool fullScreen)
{
    Widget *current = m_pFullScreen;
    if (fullScreen) {
        if (widget == current) {
            return;
        }
    } else if (widget != current) {
        return;
    }
    if (current != nullptr) {
        nwRectT<int> saved;
        saved.Set(m_FullScreenLayout);
        int width = m_Layout.right;
        saved.right = saved.right - saved.left;
        int left = m_Layout.left;
        int height = m_Layout.bottom;
        saved.bottom = saved.bottom - saved.top;
        int top = m_Layout.top;
        Widget *item = widget;
        do {
            widget = item;
            if (widget == nullptr) {
                goto restored;
            }
            widget->SetSize((widget->m_Layout.right - widget->m_Layout.left) + (saved.right - (width - left)),
                            (widget->m_Layout.bottom - widget->m_Layout.top) + (saved.bottom - (height - top)));
            item = (Widget *)widget->GetParent();
        } while (item != this);
        {
            nwRectT<int> layout = m_pFullScreen->GetLayout(widget);
            widget->SetPosition(saved.left - layout.left, saved.top - layout.top);
        }
    restored:
        m_pFullScreen = nullptr;
    }
    if (widget != nullptr && fullScreen) {
        m_FullScreenLayout = widget->GetAbsoluteLayout();
        m_pFullScreen = widget;
        nwRectT<int> absolute = widget->GetAbsoluteLayout();
        int left = m_Layout.left;
        int right = m_Layout.right;
        int top = m_Layout.top;
        int bottom = m_Layout.bottom;
        do {
            widget->SetSize((widget->m_Layout.right - widget->m_Layout.left) + ((right - left) - (absolute.right - absolute.left)),
                            (widget->m_Layout.bottom - widget->m_Layout.top) + ((bottom - top) - (absolute.bottom - absolute.top)));
            Widget *parent = (Widget *)widget->GetParent();
            if (parent == this) {
                nwRectT<int> layout = widget->GetLayout(nullptr);
                nwRectT<int> layout2 = widget->GetLayout(nullptr);
                widget->SetPosition(layout.left - absolute.left, layout2.top - absolute.top);
                return;
            }
            widget = parent;
        } while (widget != nullptr);
    }
}

// 0x341ed0
void Desktop::RegisterSystemArea(Widget *widget)
{
    Widget *area = widget;
    if (m_SystemAreas.Find(area) == -1) {
        m_SystemAreas.Add(area);
    }
}

// 0x341a70
void Desktop::UnregisterSystemArea(Widget *widget)
{
    Widget *area = widget;
    m_SystemAreas.Remove(area);
}

// 0x3199d4: the desktop less the system areas: one wider than half the desktop takes the top or the bottom (by which
// half it starts in), another the left or the right
nwRectT<int> Desktop::GetNonSystemArea()
{
    int left = 0;
    int top = 0;
    int right = m_Layout.right - m_Layout.left;
    int bottom = m_Layout.bottom - m_Layout.top;
    nwRectT<int> area(left, top, right, bottom);
    for (int i = 0; i < m_SystemAreas.m_nCount; i++) {
        nwRectT<int> layout = m_SystemAreas[i]->GetAbsoluteLayout();
        int halfWidth = (m_Layout.right - m_Layout.left) / 2;
        if (halfWidth < layout.right - layout.left) {
            if (layout.top < (m_Layout.bottom - m_Layout.top) / 2) {
                if (area.top < layout.bottom) {
                    area.top = layout.bottom;
                }
            } else if (layout.top < area.bottom) {
                area.bottom = layout.top;
            }
        } else if ((m_Layout.bottom - m_Layout.top) / 2 < layout.bottom - layout.top) {
            if (layout.right < halfWidth) {
                if (area.left < layout.right) {
                    area.left = layout.right;
                }
            } else if (layout.left < area.right) {
                area.right = layout.left;
            }
        }
    }
    return area;
}

// 0x35bcb4: the keys held, pressed and released (no key is ever held: GetKeyState says none). Tab (0x409) pressed
// moves the focus to the next widget after the focused one, among its parent's, that can take it.
void Desktop::ProcessSystemKeys()
{
    for (int key = 0; key != 0x100; key++) {
        int state = GetKeyState(key, false);
        bool pressed = false;
        if (state != 0) {
            pressed = !m_bKeyState[key];
        }
        m_bKeyPressed[key] = pressed;
        bool released = false;
        if (state == 0) {
            released = m_bKeyState[key];
        }
        m_bKeyReleased[key] = released;
        m_bKeyState[key] = state != 0;
    }
    if (m_pFocus == nullptr) {
        return;
    }
    EventDispatcher *events = Root::Events();
    for (GenericEvent *e = events->GetFirstEvent(KeyEvent::CD); e != nullptr; e = events->GetNextEvent(e, KeyEvent::CD)) {
        KeyEvent *key = (KeyEvent *)e;
        if (key->m_iKey == 0x409 && key->m_bPressed) {
            Container *focus = m_pFocus;
            Container *item = focus;
            if (focus->GetParent() != nullptr) {
                int index = focus->GetParent()->GetChildren().Find(item);
                int next = index;
                if (-1 < index) {
                    Widget *widget;
                    do {
                        Container *candidate;
                        do {
                            next = next + 1;
                            if (index + focus->GetParent()->GetChildren().m_nCount <= next) {
                                goto nextEvent;
                            }
                            int count = focus->GetParent()->GetChildren().m_nCount;
                            int slot = count != 0 ? next % count : next;
                            candidate = focus->GetParent()->GetChildren()[slot];
                            if (candidate->IsKindOf(Widget::CD)) {
                                break;
                            }
                        } while (true);
                        widget = (Widget *)candidate;
                    } while (!widget->m_bCanReceiveFocus);
                    m_pInstance->SetFocus(widget);
                    e->SetStatusFlag(GenericEvent::STATUS_HANDLED, true);
                }
            }
        }
    nextEvent:
        events = Root::Events();
    }
}

// 0x2ff6f4: always 0 (no key is ever held); in the foreground, asking about one key, it looks whether the focused
// widget that edits text is visible, and drops the answer
int Desktop::GetKeyState(int, bool any)
{
    bool foreground = Root::IsForeground();
    if ((int)any < (int)foreground && m_pFocus != nullptr && m_pFocus->CanEditText()) {
        m_pFocus->IsVisible();
    }
    return 0;
}

// 0x2db9c8: does nothing
void Desktop::SetKeyState(int, bool)
{
}

// 0x2dc9d0: never while a visible widget edits text, nor (when asked) while a modifier is held
bool Desktop::KeyWasPressed(int key, bool noModifiers)
{
    if ((m_pFocus != nullptr && m_pFocus->CanEditText() && m_pFocus->IsVisible()) ||
        (noModifiers && (Widget::Modifiers::Alt || Widget::Modifiers::Control || Widget::Modifiers::Shift))) {
        return false;
    }
    return m_bKeyPressed[key];
}

// 0x2dca68: never while a visible widget edits text, nor (when asked) while a modifier is held
bool Desktop::KeyWasReleased(int key, bool noModifiers)
{
    if ((m_pFocus != nullptr && m_pFocus->CanEditText() && m_pFocus->IsVisible()) ||
        (noModifiers && (Widget::Modifiers::Alt || Widget::Modifiers::Control || Widget::Modifiers::Shift))) {
        return false;
    }
    return m_bKeyReleased[key];
}

// 0x2ecffc: logs the key, and leaves it
bool Desktop::OnKeyInput(int, int character, bool pressed)
{
    _nwKrnOutPrintfI("Desktop::OnKey %d, %d\n", (unsigned int)character, (unsigned int)pressed);
    return false;
}

// 0x318670: the desktop's viewport and an orthographic projection of it (in the device's coordinates), no culling,
// depth test, depth writes, alpha blending and scissoring on, and the depth cleared
void Desktop::PrepareView(Renderer *renderer)
{
    nwRectT<int> view;
    view.Set(m_Layout);
    renderer->SetViewport(view);
    DeviceProfile::TransformCoordinates(view);
    NamcoWorksApi::Math::Transform projection;
    projection.SetOrtho((float)view.left, (float)view.right, (float)view.bottom, (float)view.top, -1.0f, 1.0f);
    renderer->SetProjectionMatrix(projection);
    NamcoWorksApi::Math::Transform transform;
    renderer->SetTransform(transform);
    renderer->SetCulling((System::Rendering::Culling_t)0);
    renderer->SetDepthFunc((System::Rendering::DepthFunc_t)0);
    renderer->SetDepthWrite(false);
    renderer->SetBlendFunc((System::Rendering::BlendFunc_t)2, (System::Rendering::BlendFunc_t)0);
    renderer->EnableScissorTest(true);
    renderer->ClearDepth();
}

// 0x2c19a0
void Desktop::FlushView(Renderer *renderer, Appearance *)
{
    renderer->Fence();
}

// 0x4144b8: the widgets in the desktop's appearance on the default render context, then the context menus and the
// text cursor
void Desktop::Paint(Renderer *renderer, Appearance *)
{
    Appearance *appearance = m_pAppearance;
    renderer->SetCurrentRenderContext(nullptr);
    Widget::Paint(renderer, appearance);
    renderer->SetColorModulate(Color::WHITE);
    renderer->PushColor();
    PaintContextMenus(renderer, appearance);
    DrawTextCursor(renderer, appearance);
    renderer->PopColor();
    FlushView(renderer, appearance);
}

// 0x4102f0: the wallpaper, or a gradient from grey at the top to white; nothing under another widget full screen
// (then only the children paint)
void Desktop::OnPaint(Renderer *renderer, Appearance *)
{
    if (m_pFullScreen == nullptr || m_pFullScreen == this) {
        renderer->PushColor();
        renderer->SetColor(*GetBkgColor());
        if (m_pWallpaper == nullptr) {
            Color bottom(Color::WHITE);
            unsigned char grey[3] = {0xaa, 0xaa, 0xaa};
            Color top(grey[0], grey[1], grey[2]);
            renderer->SetRasterFillMode((System::Rendering::RasterFillMode_t)1);
            renderer->SetRasterGradientRect(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
            renderer->SetRasterGradientColors(top, top, bottom, bottom);
            renderer->SetColor(Color::WHITE);
            renderer->FillRect(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
            renderer->SetRasterFillMode((System::Rendering::RasterFillMode_t)0);
        } else {
            m_pWallpaper->SetLayout(this);
            m_pWallpaper->Paint(renderer);
        }
        renderer->PopColor();
    } else {
        m_bPaintChildren = true;
    }
}

// 0x2b634c: does nothing
void Desktop::OnPostPaint(Renderer *, Appearance *)
{
}

// 0x410454: two pixels wide, the line's height, in the focused widget's text colour (the alpha blinks)
void Desktop::DrawTextCursor(Renderer *renderer, Appearance *appearance)
{
    if (m_pFocus != nullptr && m_pFocus->CanEditText() && m_pFocus->IsVisible()) {
        nwRectT<int> client = m_pFocus->GetAbsoluteClientLayout();
        int x, y, height;
        m_pFocus->GetTextCursorPosAndSize(renderer, appearance, x, y, height);
        Color colour(*m_pFocus->GetTxtColor());
        m_cTextCursorColor.r = colour.r;
        m_cTextCursorColor.g = colour.g;
        m_cTextCursorColor.b = colour.b;
        renderer->PushColor();
        renderer->SetNoClip();
        renderer->SetColor(m_cTextCursorColor);
        renderer->FillRect(client.left + x, client.top + y, 2, height);
        renderer->PopColor();
    }
}

// 0x410990: the view, then the widgets waiting to be drawn into textures, on the default render context after
void Desktop::OnPrePaint(Renderer *renderer, Appearance *appearance)
{
    PrepareView(renderer);
    for (int i = 0; i < m_PrerenderQueue.m_nCount; i++) {
        RenderWidgetToTexture(m_PrerenderQueue[i], renderer, appearance);
    }
    m_PrerenderQueue.Resize(0);
    renderer->SetCurrentRenderContext(nullptr);
}

// 0x410a1c: now, without an appearance, or at the next paint
void Desktop::PrerenderItem(Widget *widget, Renderer *renderer, bool now)
{
    Widget *item = widget;
    if (now) {
        RenderWidgetToTexture(item, renderer, nullptr);
    } else if (m_PrerenderQueue.Find(item) == -1) {
        m_PrerenderQueue.Add(item);
    }
}

// 0x410550: the widget's picture (its size rounded up to powers of 2, made again when it grows) gets a render context
// of its own; cleared to transparent, the widget paints into it (blending 2, 8), or is copied from the screen without
// a context. Drawn again when its size changed meanwhile.
void Desktop::RenderWidgetToTexture(Widget *widget, Renderer *renderer, Appearance *appearance)
{
    int width = widget->m_Layout.right - widget->m_Layout.left;
    int height = widget->m_Layout.bottom - widget->m_Layout.top;
    if (height == 0 || width == 0) {
        return;
    }
    if (widget->m_pPrerendered == nullptr) {
        widget->m_pPrerendered = new ImageData();
    }
    int textureWidth = ImageData::NormalizeImageDimension(width);
    int textureHeight = ImageData::NormalizeImageDimension(height);
    ImageData *image = widget->m_pPrerendered;
    if (image->m_nTextureWidth < textureWidth || image->m_nTextureHeight < textureHeight) {
        DeleteRenderContextForImage(renderer, image);
        renderer->DestroyTexture(widget->m_pPrerendered);
        widget->m_pPrerendered->m_iWidth = width;
        widget->m_pPrerendered->m_iHeight = height;
        widget->m_pPrerendered->m_nTextureWidth = textureWidth;
        widget->m_pPrerendered->m_nTextureHeight = textureHeight;
        widget->m_pPrerendered->m_iDataSize = textureWidth * textureHeight * 4;
        if (widget->m_pPrerendered->m_pPixels != nullptr) {
            operator delete(widget->m_pPrerendered->m_pPixels);
            widget->m_pPrerendered->m_pPixels = nullptr;
        }
        ImageData *data = widget->m_pPrerendered;
        int size = (int)data->m_iDataSize;
        data->m_pPixels = new unsigned char[(long long)size];
        widget->m_pPrerendered->m_nMinFiltering = 0;
        widget->m_pPrerendered->m_nMagFiltering = 0;
        widget->m_pPrerendered->m_bAutoMipmaps = false;
        renderer->CreateTexture(widget->m_pPrerendered);
    }
    widget->m_pPrerendered->m_iWidth = width;
    widget->m_pPrerendered->m_iHeight = height;
    renderer->PushRasterPos();
    renderer->PushClipState();
    RenderContext *context = GetRenderContextForImage(renderer, widget->m_pPrerendered, widget);
    renderer->SetCurrentRenderContext(context);
    nwRectT<int> *present = context->GetPresentRect();
    renderer->PushViewport();
    renderer->SetViewport(*present);
    renderer->PushProjectionMatrix();
    NamcoWorksApi::Math::Transform projection;
    projection.SetOrtho((float)present->left, (float)present->right, (float)present->bottom, (float)present->top, -1.0f, 1.0f);
    renderer->SetProjectionMatrix(projection);
    renderer->SetRasterPos(0, 0);
    renderer->SetDefaultClip();
    bool scissor = renderer->IsScissorTestEnabled();
    renderer->EnableScissorTest(false);
    renderer->SetDepthFunc((System::Rendering::DepthFunc_t)0);
    renderer->SetRasterBlendFuncNone();
    unsigned char clear[4] = {0, 0, 0, 0};
    Color transparent(clear[0], clear[1], clear[2], clear[3]);
    renderer->SetColor(transparent);
    renderer->FillRect(0, 0, width, height);
    renderer->Fence();
    renderer->SetBlendFunc((System::Rendering::BlendFunc_t)2, (System::Rendering::BlendFunc_t)8);
    renderer->SetColor(Color::WHITE);
    renderer->SetColorModulate(Color::WHITE);
    widget->OnPaint(renderer, appearance);
    renderer->EnableScissorTest(scissor);
    renderer->Fence();
    if (context == nullptr) {
        renderer->CopyPixelsToTexture(0, 0, width, height, widget->m_pPrerendered);
    } else {
        renderer->SetCurrentRenderContext(nullptr);
    }
    renderer->PopProjectionMatrix();
    renderer->PopViewport();
    renderer->PopClipState();
    renderer->PopRasterPos();
    if (width != widget->m_Layout.right - widget->m_Layout.left || height != widget->m_Layout.bottom - widget->m_Layout.top) {
        RenderWidgetToTexture(widget, renderer, appearance);
    }
}

// 0x348f54: a picture seen first is listed with its widget (and an empty slot); its context is made from the
// renderer's default one when there is a renderer
RenderContext *Desktop::GetRenderContextForImage(Renderer *renderer, ImageData *image, Widget *widget)
{
    if (image == nullptr) {
        return nullptr;
    }
    Widget *item = widget;
    ImageData *picture = image;
    int index = m_PrerenderImages.Find(picture);
    if (index < 0) {
        m_PrerenderImages.Add(picture);
        m_PrerenderedWidgets.Add(item);
        RenderContext *none = nullptr;
        m_PrerenderContexts.Add(none);
        index = m_PrerenderImages.m_nCount - 1;
    }
    if (m_PrerenderContexts[index] == nullptr && renderer != nullptr) {
        RenderContext *base = renderer->GetDefaultRenderContext();
        m_PrerenderContexts[index] = base->CreateCompatibleContext(picture);
    }
    return m_PrerenderContexts[index];
}

// 0x3182c0: the picture keeps its slot
void Desktop::DeleteRenderContextForImage(Renderer *, ImageData *image)
{
    if (image == nullptr) {
        return;
    }
    ImageData *picture = image;
    int index = m_PrerenderImages.Find(picture);
    if (-1 < index) {
        RenderContext *context = m_PrerenderContexts[index];
        if (context != nullptr) {
            delete context;
            m_PrerenderContexts[index] = nullptr;
        }
    }
}

// 0x410ffc: the GL context was lost: every picture's context and texture data go (the pictures too), and each widget
// is queued to be drawn again
void Desktop::OnContextDestroyed()
{
    if (m_pInstance == nullptr) {
        return;
    }
    for (int i = 0; i < m_pInstance->m_PrerenderedWidgets.m_nCount; i++) {
        ImageData *image = m_pInstance->m_PrerenderImages[i];
        if (m_pInstance->m_PrerenderContexts[i] != nullptr) {
            delete m_pInstance->m_PrerenderContexts[i];
            m_pInstance->m_PrerenderContexts[i] = nullptr;
        }
        image->ClearTexDataWithoutTextureDestroy();
        if (image != nullptr) {
            delete image;
        }
        m_pInstance->m_PrerenderedWidgets[i]->m_pPrerendered = nullptr;
    }
    m_pInstance->m_PrerenderImages.Resize(0);
    m_pInstance->m_PrerenderContexts.m_nCount = 0;
    for (int i = 0; i < m_pInstance->m_PrerenderedWidgets.m_nCount; i++) {
        Widget *widget = m_pInstance->m_PrerenderedWidgets[i];
        widget->PrepareWidgetForRenderToTexture(true);
        m_pInstance->PrerenderItem(m_pInstance->m_PrerenderedWidgets[i], nullptr, false);
    }
    m_pInstance->m_PrerenderedWidgets.Resize(0);
}

} }
