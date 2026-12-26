// NamcoWorks::Grin::Widget, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/DynamicLayout.h"
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/Grin/Effects/GradientFill.h"
#include "NamcoWorks/Grin/Standard/Window.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Text/TextRenderer.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorksApi/Time/HighResTimer.h"
#include <cmath>

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;
using System::Reflection::nwObject;
using System::Rendering::Renderer;
using System::Importers::Font;

ClassDesc *Widget::CD;
bool Widget::Modifiers::Space;
bool Widget::Modifiers::CapsLock;
bool Widget::Modifiers::Shift;
bool Widget::Modifiers::Alt;
bool Widget::Modifiers::Control;

// 0x39eb20
Widget::Widget(const char *name) : GrinItem(name)
{
    m_Layout.bottom = 0;
    m_Layout.right = 0;
    m_Layout.top = 0;
    m_Layout.left = 0;
    m_ClientOffsets.bottom = 0;
    m_ClientOffsets.right = 0;
    m_ClientOffsets.top = 0;
    m_ClientOffsets.left = 0;
    m_LastSize.bottom = 0;
    m_LastSize.right = 0;
    m_LastSize.top = 0;
    m_LastSize.left = 0;
    m_iMinHeight = 0;
    m_iMinWidth = 0;
    m_bVisible = true;
    m_bPaintBackground = false;
    m_i1e8 = 1;
    m_b1ec = false;
    m_pAppearance = nullptr;
    m_pScroller = new ElasticScroller(this);
    m_bCaptionChanged = false;
    m_cColor = Color(Color::WHITE);
    m_cBkgColor = Color(Color::TRANSPARENCY);
    unsigned char red = 70, green = 70, blue = 70;
    m_cTxtColor = Color(red, green, blue);
    m_bCanReceiveFocus = false;
    m_bCanEditText = false;
    m_pContextMenu = nullptr;
    m_iStyle = 0;
    m_MultiTouchEnable = false;
    m_iSystemFontIndex = 0;
    m_bModal = false;
    m_bReceiveInput = true;
    m_pFont = nullptr;
    m_iFontSize = -1;
    m_bCheckingUID = false;
    m_pPrerendered = nullptr;
    m_pFillMode.m_pObjectClass = Effects::GradientFill::CD;
    m_bPixelsValid = false;
    m_nPixelsTime = 0;
    m_iCursor = 0;
    m_pDynamicLayout.m_pObject = nullptr;
    Widget::DoAddProperties();
}

// 0x39ef28
void *Widget::InstantiateClass()
{
    return new Widget("Widget");
}

// 0x2b34ac
ClassDesc *Widget::GetCD()
{
    return CD;
}

// 0x357bcc
bool Widget::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3563c8
bool Widget::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b045c: the children go first; the desktop forgets the widget, and its texture, dynamic layout, fill and scroller
// are deleted
Widget::~Widget()
{
    DeleteAllChildren();
    if (Desktop::m_pInstance != nullptr) {
        Desktop::m_pInstance->RemovePrerenderedItem(this);
    }
    if (Renderer::m_pKernelModuleInst != nullptr) {
        Renderer::m_pKernelModuleInst->DestroyTexture(m_pPrerendered);
    }
    if (m_pPrerendered != nullptr) {
        delete m_pPrerendered;
        m_pPrerendered = nullptr;
    }
    if (Desktop::m_pInstance != nullptr) {
        Desktop::m_pInstance->NotifyDestroy(this);
    }
    if (m_pDynamicLayout.m_pObject != nullptr) {
        delete m_pDynamicLayout.m_pObject;
        m_pDynamicLayout.m_pObject = nullptr;
    }
    if (m_pFillMode.m_pObject != nullptr) {
        delete m_pFillMode.m_pObject;
        m_pFillMode.m_pObject = nullptr;
    }
    if (m_pScroller != nullptr) {
        delete m_pScroller;
        m_pScroller = nullptr;
    }
}

// 0x32e4c4: the class name either way
String Widget::GetDescription()
{
    if (m_sCaption.m_sValue.Length() == 0) {
        return String(GetCD()->m_sName);
    }
    String text;
    text.Printf("%s", GetCD()->m_sName.c_str());
    return String(text);
}

// 0x38ec4c: a dynamic layout set as a property is attached; a position or size property moves or sizes the widget;
// a font file property loads the font (none when it is not found) and the system font index takes the appearance's;
// either way the letter spacing becomes the font's, and an unset font size the font's height scaled by the device.
// A caption set as a property forgets its text ID.
void Widget::OnPropertyChanged(nw_property *property)
{
    GrinItem::OnPropertyChanged(property);
    if (property == &m_pDynamicLayout && GetDynamicLayout(true) != nullptr) {
        GetDynamicLayout(false)->AttachTo(this);
    }
    if (property == &m_iPositionWidth) {
        SetSize(m_iPositionWidth.m_iValue, m_Layout.bottom - m_Layout.top);
    }
    if (property == &m_iPositionHeight) {
        SetSize(m_Layout.right - m_Layout.left, m_iPositionHeight.m_iValue);
    }
    if (property == &m_iPositionX) {
        SetPosition(m_iPositionX.m_iValue, m_Layout.top);
    }
    if (property == &m_iPositionY) {
        SetPosition(m_Layout.left, m_iPositionY.m_iValue);
    }
    System::Resources::ResourceManager *resources = System::Resources::ResourceManager::m_pKernelModuleInst;
    if (property == &m_sFontName && System::Resources::ResourceManager::m_pKernelModuleInst != nullptr) {
        System::IO::FileType_t type = (System::IO::FileType_t)0xc;
        System::IO::FileDescriptor file(m_sFontName.m_sValue, type);
        System::Resources::ResourceItem *item = resources->GetResource(file);
        if (item == nullptr) {
            m_pFont = nullptr;
            m_sFontName.m_sValue = "";
        } else {
            m_pFont = (Font *)item->m_pData;
        }
        if (m_pFont == nullptr) {
            m_iFontLetterSpacing.m_iValue = 0;
        } else {
            m_iFontLetterSpacing.m_iValue = m_pFont->GetLetterSpacing();
            if (m_iFontSize.m_iValue < 1) {
                int height = m_pFont->GetFontHeight();
                m_iFontSize.m_iValue = (height * System::Configuration::DeviceProfile::m_nFontScaling) / 100;
            }
        }
    }
    if (property == &m_iSystemFontIndex && GetFont() != nullptr) {
        m_iFontLetterSpacing.m_iValue = GetFont()->GetLetterSpacing();
        if (m_iFontSize.m_iValue < 1) {
            int height = GetFont()->GetFontHeight();
            m_iFontSize.m_iValue = (height * System::Configuration::DeviceProfile::m_nFontScaling) / 100;
        }
    }
    if (property == &m_sCaption) {
        m_sCaptionId = (const char *)nullptr;
    }
}

// 0x349544: the same as GrinItem's
void Widget::OnDeserialized()
{
    for (int i = 0; i < m_ReadChildren.m_nCount; i++) {
        m_ReadChildren[i]->SetParent(this);
    }
    m_ReadChildren.Clear();
}

// 0x394668: the caption and the ID are added again, under "Widget"
void Widget::DoAddProperties()
{
    GrinItem::DoAddProperties();
    AddCategory("Widget");
    m_sParentName.SetReadOnly(true);
    AddProperty("Parent", "m_sParentName", &m_sParentName);
    AddProperty("Caption", "m_sCaption", &m_sCaption);
    m_sCaptionId.SetReadOnly(true);
    AddProperty("Caption ID", "m_sCaptionId", &m_sCaptionId);
    AddProperty("ID", "m_uidName", &m_uidName);
    AddCategory("Layout");
    AddProperty("Left", "m_iPositionX", &m_iPositionX);
    AddProperty("Top", "m_iPositionY", &m_iPositionY);
    AddProperty("Width", "m_iPositionWidth", &m_iPositionWidth);
    AddProperty("Height", "m_iPositionHeight", &m_iPositionHeight);
    AddProperty("Dynamic layout", "m_pDynamicLayout", &m_pDynamicLayout);
    AddProperty("Multi touch enable", "m_MultiTouchEnable", &m_MultiTouchEnable);
    AddCategory("Fonts and texts");
    AddProperty("System font index", "m_iSystemFontIndex", &m_iSystemFontIndex);
    AddProperty("Font", "m_sFontName", &m_sFontName);
    AddProperty("Font size", "m_iFontSize", &m_iFontSize);
    AddProperty("Font letter spacing", "m_iFontLetterSpacing", &m_iFontLetterSpacing);
    AddCategory("Colors");
    AddProperty("Background color", "m_cBkgColor", &m_cBkgColor);
    AddProperty("Text color", "m_cTxtColor", &m_cTxtColor);
    AddProperty("Modulate color", "m_cColor", &m_cColor);
    AddCategory("Fill mode");
    AddProperty("Gradient", "m_pFillMode", &m_pFillMode);
}

// 0x37fb08: a widget with no appearance of its own records its parent's caption (or else its description) and takes
// the parent's appearance
void Widget::OnParentChanged(Container *oldParent)
{
    GrinItem::OnParentChanged(oldParent);
    Container *parent = m_pParent;
    if (parent != nullptr && m_pAppearance == nullptr) {
        if (parent->IsKindOf(GrinItem::CD)) {
            StringUTF8 caption = ((GrinItem *)m_pParent)->GetCaption();
            m_sParentName = caption.c_str();
        }
        if (m_sParentName.m_sValue.Length() == 0) {
            String description = m_pParent->GetDescription();
            m_sParentName = description;
        }
        SetAppearance(((Widget *)m_pParent)->GetAppearance());
    }
    OnParentResized();
}

// 0x39190c: the scroller, then the dynamic layout; the result is 0
int Widget::OnUpdate(long long ticks)
{
    m_pScroller->OnUpdate(ticks);
    ApplyDynamicLayout();
    return 0;
}

// 0x35bf00: when the state changes, a widget that was disabled (so is now enabled) loses the focus it had
void Widget::Enable(bool enable)
{
    bool enabled = (bool)m_bEnabled;
    if (enable != enabled) {
        Container::Enable(enable);
        if (!enabled && HasFocus()) {
            Desktop::m_pInstance->SetFocus(nullptr);
        }
    }
}

// 0x38a90c: a held touch opens the context menu; on a scrollable widget the scrolling touches scroll it; a moved touch
// drags a movable widget (but not the full screen one), and a movable widget takes a touch down
bool Widget::OnTouch(TouchOutputEvent *event)
{
    int dx = (int)event->m_iX - (int)event->m_iLastX;
    int dy = (int)event->m_iY - (int)event->m_iLastY;
    if (event->m_eType == 0xb) {
        m_OnContextMenu.DoHandle();
        Desktop::m_pInstance->ShowContextMenu(false, false);
        Desktop::m_pInstance->ShowContextMenu(true, false);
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
        if (event->m_eType == 2 && this != Desktop::m_pInstance->GetFullScreen() && (m_Bits.m_Bytes[0] & 5) != 0) {
            m_Layout.Offset(dx, dy);
            return true;
        }
    } else if ((m_Bits.m_Bytes[0] & 5) != 0) {
        return event->m_eType == 0;
    }
    return false;
}

// 0x2b67b0
bool Widget::OnAccelerometer()
{
    return false;
}

// 0x37fd58: the widget is resized, and an event tells of the new caption
void Widget::OnCaptionChanged()
{
    GrinItem::OnCaptionChanged();
    OnResize();
    m_bCaptionChanged = true;
    if (System::Kernel::Root::Events() != nullptr) {
        System::Events::EventDispatcher *events = System::Kernel::Root::Events();
        events->BroadcastEvent(new WidgetEvent(this, WidgetEvent::EVENT_CAPTION_CHANGED, 0));
    }
}

// 0x413e9c: needs a renderer and an appearance (given, or its own; the one painted with is GetAppearance's). It is
// drawn at its position, with its colour multiplied in, clipped to itself: the background, then itself (its texture
// when it has one), then, clipped to its client area, its children (the always on top ones last), each only while the
// renderer's modulate colour is not transparent. The scroll bar and the owned items are drawn after, unclipped. With a
// full screen widget only it paints itself.
void Widget::Paint(Renderer *renderer, Appearance *appearance)
{
    if (!m_bVisible) {
        return;
    }
    if (appearance == nullptr && m_pAppearance == nullptr) {
        return;
    }
    if (renderer == nullptr) {
        return;
    }
    renderer->PushRasterPos();
    renderer->PushClipState();
    renderer->OffsetRasterPos(m_Layout.left, m_Layout.top);
    Color modulate(renderer->m_ColorModulate);
    Widget *fullScreen = Desktop::m_pInstance->GetFullScreen();
    bool skipOwnPaint = false;
    if (fullScreen != nullptr) {
        if (fullScreen == this) {
            Desktop::m_pInstance->m_bPaintChildren = false;
        }
        skipOwnPaint = Desktop::m_pInstance->m_bPaintChildren;
    }
    Font *font = GetFont();
    System::Text::TextRenderer text(font, (int)m_iFontLetterSpacing, 1.0f, 1.0f, 1.0f, 1.0f);
    if (font != nullptr) {
        text.SetFontHeight((int)m_iFontSize);
    }
    Appearance *used = GetAppearance();
    if (!modulate.IsWhite()) {
        Color product = m_cColor.m_Value * modulate;
        renderer->SetColorModulate(product);
    }
    Effects::GradientFill *fill = (Effects::GradientFill *)m_pFillMode.m_pObject;
    if (fill != nullptr) {
        fill->Begin(renderer, this);
    }
    OnPrePaint(renderer, used);
    int width = m_Layout.right - m_Layout.left;
    if (0 < width) {
        int height = m_Layout.bottom - m_Layout.top;
        if (0 < height) {
            nwRectT<int> clip = renderer->SetClip(0, 0, width, height, false);
            if (0 < clip.right - clip.left && 0 < clip.bottom - clip.top) {
                if (m_cBkgColor.m_Value.a != 0 && m_bPaintBackground) {
                    renderer->PushColor();
                    Color background = (Color)m_cBkgColor;
                    renderer->SetColor(background);
                    renderer->FillRect(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
                    renderer->PopColor();
                }
                if (!skipOwnPaint) {
                    if (m_pPrerendered == nullptr) {
                        OnPaint(renderer, used);
                    } else {
                        if (Desktop::m_pInstance == this) {
                            renderer->SetRasterBlendFuncNone();
                        } else {
                            renderer->SetRasterBlendFuncDefault();
                        }
                        renderer->SetColor(Color::WHITE);
                        int unit = 0;
                        renderer->SetTexture(unit, m_pPrerendered);
                        int imageWidth = (int)m_pPrerendered->m_iWidth;
                        int imageHeight = (int)m_pPrerendered->m_iHeight;
                        int texWidth = (int)m_pPrerendered->m_iWidth;
                        int texHeight = (int)m_pPrerendered->m_iHeight;
                        renderer->DrawTexi(0, 0, imageWidth, imageHeight, 0, 0, texWidth, texHeight, 0, 0);
                        if (Desktop::m_pInstance == this) {
                            renderer->SetRasterBlendFuncDefault();
                        }
                    }
                }
                renderer->SetClip(m_ClientOffsets.left, m_ClientOffsets.top,
                                  ((m_Layout.right - m_Layout.left) - m_ClientOffsets.left) - m_ClientOffsets.right,
                                  ((m_Layout.bottom - m_Layout.top) - m_ClientOffsets.top) - m_ClientOffsets.bottom, false);
                renderer->OffsetRasterPos(m_ClientOffsets.left, m_ClientOffsets.top);
                if (modulate.a != 0) {
                    bool onTop = false;
                    for (int i = 0; i < m_Children.m_nCount; i++) {
                        if (m_Children[i]->IsKindOf(CD)) {
                            if (m_Children[i]->m_Bits.Get(BIT_ALWAYS_ON_TOP)) {
                                onTop = true;
                            } else if (onTop) {
                                RearrangeAlwaysOnTop();
                                break;
                            }
                        }
                    }
                    for (int i = 0; i < m_Children.m_nCount; i++) {
                        if (m_Children[i]->IsKindOf(CD)) {
                            ((Widget *)m_Children[i])->Paint(renderer, used);
                        }
                    }
                }
                OnPostPaint(renderer, used);
            }
        }
    }
    renderer->PopClipState();
    m_pScroller->OnPaint(renderer, used);
    renderer->PopRasterPos();
    renderer->SetColorModulate(modulate);
    if (m_pFillMode.m_pObject != nullptr) {
        ((Effects::GradientFill *)m_pFillMode.m_pObject)->End(renderer);
    }
    for (int i = 0; i < m_Siblings.m_nCount; i++) {
        if (m_Siblings[i]->IsKindOf(CD)) {
            ((Widget *)m_Siblings[i])->Paint(renderer, used);
        }
    }
}

// 0x2b6624
void Widget::OnPaint(Renderer *, Appearance *)
{
}

// 0x2b6628: asks the renderer whether it is a Window, and does nothing with the answer
void Widget::OnPrePaint(Renderer *renderer, Appearance *)
{
    ((nwObject *)renderer)->IsKindOf(Standard::Window::CD);
}

// 0x2b6660
void Widget::OnPostPaint(Renderer *, Appearance *)
{
}

// 0x2b666c
void Widget::Show(bool show)
{
    m_bVisible = show;
}

// 0x35be8c: no longer modal, hidden, and without the focus
void Widget::Hide()
{
    SetModal(false);
    Show(false);
    if (HasFocus()) {
        Desktop::m_pInstance->SetFocus(nullptr);
    }
}

// 0x2bbd14: within the layout, edges included
bool Widget::PerformHitTest(const int &x, const int &y)
{
    return m_Layout.Contains(x, y);
}

// 0x2bbd20: a corner of the rectangle is within the layout
bool Widget::PerformHitTest(nwRectT<int> &rect)
{
    int corners[8];
    for (int i = 0; i < 8; i += 2) {
        corners[i + 1] = 0;
        corners[i] = 0;
    }
    corners[0] = rect.left;
    corners[1] = rect.top;
    corners[2] = rect.right;
    corners[3] = rect.top;
    corners[4] = rect.right;
    corners[5] = rect.bottom;
    corners[6] = rect.left;
    corners[7] = rect.bottom;
    bool inside = false;
    for (int i = 0; i < 8; i += 2) {
        inside = m_Layout.Contains(corners[i], corners[i + 1]);
        if (inside) {
            break;
        }
    }
    return inside;
}

// 0x347244: while visible and enabled, the owned items first (front to back), then for a touch down or a held touch
// only one within the widget; the touch is made relative to the client area for the children (front to back), then the
// widget's own OnTouch
bool Widget::DoTouchEvent(TouchOutputEvent *event)
{
    if (!m_bVisible) {
        return false;
    }
    if (m_bEnabled.m_iValue == 0) {
        return false;
    }
    Array<Container *> owned(m_Siblings);
    bool handled = false;
    for (int i = owned.m_nCount - 1; i > -1; i--) {
        if (owned[i]->IsKindOf(CD) && ((Widget *)owned[i])->DoTouchEvent(event)) {
            handled = true;
            break;
        }
    }
    if (!handled) {
        if (event->m_eType == 0xb || event->m_eType == 0) {
            int y = (int)event->m_iY;
            if (!m_Layout.Contains((int)event->m_iX, y)) {
                return false;
            }
        }
    }
    short dx = (short)(m_Layout.left + m_ClientOffsets.left);
    short dy = (short)(m_Layout.top + m_ClientOffsets.top);
    event->Offset((short)-dx, (short)-dy);
    bool result;
    if (handled) {
        result = true;
    } else {
        Array<Container *> children(m_Children);
        bool taken = false;
        for (int i = children.m_nCount - 1; i > -1; i--) {
            if (children[i]->IsKindOf(CD) && ((Widget *)children[i])->DoTouchEvent(event)) {
                taken = true;
                break;
            }
        }
        if (taken) {
            result = true;
        } else {
            result = OnTouch(event);
        }
    }
    event->Offset(dx, dy);
    return result;
}

// 0x2b67b8
bool Widget::DoAccelerometerEvent()
{
    return false;
}

// 0x2c1b64: the widget children are told their parent was resized, then the resize handlers
void Widget::OnResize()
{
    for (int i = 0; i < m_Children.m_nCount; i++) {
        if (m_Children[i]->IsKindOf(CD)) {
            ((Widget *)m_Children[i])->OnParentResized();
        }
    }
    m_OnResize.DoHandle();
}

// 0x352650: the letter spacing becomes the font's, and an unset font size the font's height scaled by the device
void Widget::OnAppearanceChanged(Appearance *)
{
    if (GetFont() != nullptr) {
        m_iFontLetterSpacing.m_iValue = GetFont()->GetLetterSpacing();
        if (m_iFontSize.m_iValue < 1) {
            int height = GetFont()->GetFontHeight();
            m_iFontSize.m_iValue = (height * System::Configuration::DeviceProfile::m_nFontScaling) / 100;
        }
    }
}

// 0x2b67e4
void Widget::OnStyleChanged(const int &)
{
}

// 0x2b67f8
void Widget::OnMeasureScrollBars(nwRectT<int> &, nwRectT<int> &)
{
}

// 0x2b67fc
bool Widget::OnTouchScrollBars(TouchOutputEvent *)
{
    return false;
}

// 0x2b6670
void Widget::SetLayout(const nwRectT<int> &layout)
{
    SetLayout(layout.left, layout.top, layout.right - layout.left, layout.bottom - layout.top);
}

// 0x38d5d8
void Widget::SetLayout(int x, int y, int width, int height)
{
    SetPosition(x, y);
    SetSize(width, height);
    SetDynamicLayoutUpdate();
}

// 0x2b67c0: two pixels in, the widget's height less four
void Widget::GetTextCursorPosAndSize(Renderer *, Appearance *, int &x, int &y, int &height)
{
    height = (m_Layout.bottom - m_Layout.top) - 4;
    x = 2;
    y = 2;
}

// 0x2b66ac: the extent of the visible widget children (from 0, 0), or the widget's own size when there is none
void Widget::ComputeSize(nwRectT<int> &size)
{
    size.left = 0;
    bool found = false;
    size.top = 0;
    size.right = 0;
    size.bottom = 0;
    for (int i = 0; i < m_Children.m_nCount; i++) {
        if (m_Children[i]->IsKindOf(CD)) {
            Widget *child = (Widget *)m_Children[i];
            if (child->IsVisible()) {
                if (size.right < child->m_Layout.right) {
                    size.right = child->m_Layout.right;
                }
                found = true;
                if (size.bottom < child->m_Layout.bottom) {
                    size.bottom = child->m_Layout.bottom;
                }
            }
        }
    }
    if (!found) {
        int right = m_Layout.right;
        int left = m_Layout.left;
        int top = m_Layout.top;
        int bottom = m_Layout.bottom;
        size.left = 0;
        size.top = 0;
        size.right = right - left;
        size.bottom = bottom - top;
    }
}

// 0x2db5c8: the parent and the owner are activated
void Widget::Activate()
{
    Container *parent = GetParent();
    if (parent != nullptr) {
        ((Widget *)parent)->Activate();
    }
    Container *owner = GetOwner();
    if (owner != nullptr) {
        ((Widget *)owner)->Activate();
    }
}

// 0x2b34bc
void Widget::OnWidgetDropped(Widget *)
{
}

// 0x2b67f0
void Widget::InvalidatePixels()
{
    m_bPixelsValid = false;
}

// 0x2b67e8
void Widget::SetFont(Font *font)
{
    m_pFont = font;
}

// 0x2b6804
bool Widget::IsScrollable(ScrollDirection_t direction) const
{
    return m_pScroller->IsScrollable(direction);
}

// 0x2b6830
bool Widget::IsScrolling() const
{
    return m_pScroller->IsScrolling();
}

// 0x2b685c
void Widget::ScrollManual(float dx, float dy, bool stop)
{
    m_pScroller->ScrollManual(dx, dy, stop);
}

// 0x2b68b0
void Widget::ScrollInertial(float speedX, float speedY)
{
    m_pScroller->ScrollInertial(speedX, speedY);
}

// 0x2b6888: towards 0, 0
void Widget::ScrollToTarget(float offsetX, float offsetY, float speedX, float speedY)
{
    ScrollToTarget(offsetX, offsetY, speedX, speedY, 0.0f, 0.0f);
}

// 0x2ba7ec: only for offsets of 0 or more
bool Widget::ScrollToTarget(float offsetX, float offsetY, float speedX, float speedY, float targetX, float targetY)
{
    if (0.0f <= offsetX && 0.0f <= offsetY) {
        m_pScroller->ScrollToTarget(offsetX, offsetY, speedX, speedY, targetX, targetY);
        return true;
    }
    return false;
}

// 0x2b68dc
void Widget::StopScrolling()
{
    m_pScroller->StopScrolling();
}

// 0x2b6908
void Widget::ScrollBounceBack()
{
    m_pScroller->ScrollBounceBack();
}

// 0x2b6934
void Widget::SetScrollStyle(ScrollStyle_t style)
{
    m_pScroller->SetScrollStyle(style);
}

// 0x2b6960
void Widget::SetScrollElasticity(int x, int y)
{
    ElasticScroller *scroller = m_pScroller;
    scroller->m_iElasticityX = x;
    scroller->m_iElasticityY = y;
}

// 0x38c1cc: the widget is moved and the scroller's speeds stopped
void Widget::SetScrollOffset(int x, int y)
{
    SetPosition(x, y);
    ElasticScroller *scroller = m_pScroller;
    scroller->m_fSpeedX = 0.0f;
    scroller->m_fSpeedY = 0.0f;
}

// 0x2b34c0
bool Widget::PrepareWidgetForRenderToTexture(bool prepare)
{
    return prepare;
}

// 0x2b6978
int Widget::GetScrollOffsetX()
{
    return m_pScroller->GetScrollOffsetX();
}

// 0x2b699c
int Widget::GetScrollOffsetY()
{
    return m_pScroller->GetScrollOffsetY();
}

// 0x2b69c0
void Widget::RefreshScrollArea()
{
    m_pScroller->RefreshScrollArea();
}

// 0x3899e4: the position properties follow; the scroller takes it as the start unless it is the one moving the widget
void Widget::SetPosition(int x, int y)
{
    int top = y;
    m_Layout.MoveTo(x, top);
    m_iPositionX.m_iValue = x;
    ElasticScroller *scroller = m_pScroller;
    m_iPositionY.m_iValue = top;
    if (scroller->m_bFollowPosition) {
        scroller->m_iStartX = x;
        scroller->m_iStartY = top;
        scroller->RefreshScrollArea();
    }
    SetDynamicLayoutUpdate();
}

// 0x38c654: at least the minimum size; nothing happens when the size is the one last set, or is negative
void Widget::SetSize(int width, int height)
{
    if (width < m_iMinWidth) {
        width = m_iMinWidth;
    }
    if (height < m_iMinHeight) {
        height = m_iMinHeight;
    }
    if ((width != m_LastSize.right - m_LastSize.left || height != m_LastSize.bottom - m_LastSize.top) && -1 < width && -1 < height) {
        m_Layout.right = m_Layout.left + width;
        m_Layout.bottom = m_Layout.top + height;
        UpdateDynamicLayoutObjectSize(width, height);
        OnResize();
        m_iPositionWidth.m_iValue = width;
        m_iPositionHeight.m_iValue = height;
        m_LastSize.right = m_LastSize.left + width;
        m_LastSize.bottom = m_LastSize.top + height;
    }
}

// 0x38d6b0: the client area's size
void Widget::SetClientSize(const int &width, const int &height)
{
    SetSize(width + m_ClientOffsets.left + m_ClientOffsets.right, height + m_ClientOffsets.top + m_ClientOffsets.bottom);
}

// 0x2dcc84
void Widget::SetClientOffsets(const int &left, const int &top, const int &right, const int &bottom)
{
    m_ClientOffsets.left = left;
    m_ClientOffsets.top = top;
    m_ClientOffsets.right = right;
    m_ClientOffsets.bottom = bottom;
    OnResize();
}

// 0x2dc904
void Widget::SetMinimumSize(int width, int height)
{
    m_iMinWidth = width;
    m_iMinHeight = height;
}

// 0x38d618: the parent widget's size (not its client area's), from 0, 0
void Widget::FitToParent()
{
    if (GetParent() != nullptr && GetParent()->IsKindOf(CD)) {
        Widget *parent = (Widget *)GetParent();
        SetPosition(0, 0);
        SetSize(parent->m_Layout.right - parent->m_Layout.left, parent->m_Layout.bottom - parent->m_Layout.top);
    }
}

// 0x319e4c: the widget takes its children's extent, then is scrolled back by where that puts it
void Widget::AutosizeToChildren()
{
    nwRectT<int> layout = GetLayout(nullptr);
    float x = (float)layout.left;
    layout = GetLayout(nullptr);
    float y = (float)layout.top;
    layout.bottom = 0;
    layout.right = 0;
    layout.top = 0;
    layout.left = 0;
    ComputeSize(layout);
    SetLayout(layout);
    ScrollManual(x - (float)layout.left, y - (float)layout.top, true);
    OnResize();
}

// 0x3195c4: the layout, or else relative to another widget (by both absolute layouts)
nwRectT<int> Widget::GetLayout(Widget *relativeTo)
{
    nwRectT<int> result;
    if (relativeTo == nullptr) {
        result.Set(m_Layout);
        return result;
    }
    nwRectT<int> other = relativeTo->GetAbsoluteLayout();
    nwRectT<int> own = GetAbsoluteLayout();
    int dx = -other.left;
    int dy = -other.top;
    own.Offset(dx, dy);
    result.Set(own);
    return result;
}

// 0x3187a8: inside the client offsets, from the widget's corner
nwRectT<int> Widget::GetClientRect()
{
    nwRectT<int> rect;
    rect.Set(m_ClientOffsets);
    rect.right = (m_Layout.right - m_Layout.left) - rect.right;
    rect.bottom = (m_Layout.bottom - m_Layout.top) - rect.bottom;
    return rect;
}

// 0x31964c: offset by each parent's position and client offsets up the tree; an owner adds neither its position nor
// its client offsets, and the parents above it count again
nwRectT<int> Widget::GetAbsoluteLayout()
{
    nwRectT<int> result;
    result.bottom = 0;
    result.right = 0;
    result.top = 0;
    result.left = 0;
    result.Set(m_Layout);
    nwRectT<int> client;
    bool owned = false;
    Widget *item = (Widget *)GetParent();
    if (item == nullptr) {
        owned = true;
        item = (Widget *)GetOwner();
    }
    while (item != nullptr) {
        nwRectT<int> layout = item->GetLayout(nullptr);
        nwRectT<int> rect = item->GetClientRect();
        client = rect;
        if (owned) {
            int zero = 0;
            layout.MoveTo(0, zero);
            zero = 0;
            client.MoveTo(0, zero);
        }
        owned = false;
        int dx = layout.left + client.left;
        int dy = layout.top + client.top;
        result.Offset(dx, dy);
        Widget *next = (Widget *)item->GetParent();
        if (next == nullptr) {
            owned = true;
            next = (Widget *)item->GetOwner();
        }
        item = next;
    }
    int zero = 0, zero2 = 0;
    result.Offset(zero, zero2);
    return result;
}

// 0x31a310: the absolute layout moved by the client area's corner
nwRectT<int> Widget::GetAbsoluteClientLayout()
{
    nwRectT<int> result = GetAbsoluteLayout();
    nwRectT<int> client = GetClientRect();
    int dx = client.left;
    int dy = client.top;
    result.Offset(dx, dy);
    return result;
}

// 0x319824: the absolute corner is added to the values given
void Widget::GetAbsolutePosition(int &x, int &y)
{
    nwRectT<int> layout = GetAbsoluteLayout();
    x = x + layout.left;
    y = y + layout.top;
}

// 0x2dcbe4: with no texture and a parent: below 0, or past the parent's height
bool Widget::IsClippedY(int y)
{
    if (m_pPrerendered == nullptr && GetParent() != nullptr) {
        Widget *parent = (Widget *)GetParent();
        bool clipped = true;
        if (-1 < y) {
            clipped = parent->m_Layout.bottom - parent->m_Layout.top < y;
        }
        return clipped;
    }
    return false;
}

// 0x35211c: the widget's own, else the desktop's, unless the running process has another first widget, whose
// appearance is taken
Appearance *Widget::GetAppearance()
{
    Appearance *appearance = m_pAppearance;
    if (appearance == nullptr) {
        appearance = Desktop::m_pInstance->GetAppearance();
        int process = System::Kernel::Root::GetCurrentTimesliceProcess();
        if (0 < process) {
            Array<System::Kernel::KernelProcess *> *processes = System::Kernel::Root::GetRunningProcesses();
            if (process < processes->m_nCount) {
                Array<void *> widgets;
                (*processes)[process - 1]->GetUserInterfaceElements(widgets);
                if (widgets.m_nCount != 0) {
                    Widget *first = (Widget *)widgets[0];
                    if (first != this && first != nullptr) {
                        appearance = first->GetAppearance();
                    }
                }
            }
        }
    }
    return appearance;
}

// 0x352210: a widget with no font size set takes its parent's (or owner's); the children and owned items take the
// appearance too, unless they made their own
void Widget::SetAppearance(Appearance *appearance)
{
    Appearance *previous = m_pAppearance;
    m_pAppearance = appearance;
    Container *from = nullptr;
    if (((int)m_iFontSize < 1 && (from = m_pParent) != nullptr) || ((int)m_iFontSize < 1 && (from = m_pOwner) != nullptr)) {
        m_iFontSize = ((Widget *)from)->m_iFontSize;
    }
    for (int i = 0; i < m_Children.m_nCount; i++) {
        if (m_Children[i]->IsKindOf(CD)) {
            Widget *child = (Widget *)m_Children[i];
            if (child->GetAppearance() == nullptr || child != child->GetAppearance()->GetCreator()) {
                child->SetAppearance(appearance);
            }
        }
    }
    for (int i = 0; i < m_Siblings.m_nCount; i++) {
        if (m_Siblings[i]->IsKindOf(CD)) {
            Widget *item = (Widget *)m_Siblings[i];
            if (item->GetAppearance() == nullptr || item != item->GetAppearance()->GetCreator()) {
                item->SetAppearance(appearance);
            }
        }
    }
    if (previous != m_pAppearance) {
        OnAppearanceChanged(previous);
    }
}

// 0x3523b8: its own, else the appearance's for the system font index
Font *Widget::GetFont()
{
    Font *font = m_pFont;
    if (font == nullptr) {
        Appearance *appearance = GetAppearance();
        if (appearance != nullptr) {
            font = appearance->GetFont(m_iSystemFontIndex.m_iValue);
        }
    }
    return font;
}

// 0x2f1be4
int Widget::GetFontSize()
{
    return (int)m_iFontSize;
}

// 0x2f536c
void Widget::SetFontSize(const int &size)
{
    m_iFontSize = size;
}

// 0x2f5364
void Widget::SetSystemFontIndex(int index)
{
    m_iSystemFontIndex = index;
}

// 0x2dc910
Color *Widget::GetBkgColor()
{
    return &m_cBkgColor.m_Value;
}

// 0x2f6d40
void Widget::SetBkgColor(const Color &color)
{
    m_cBkgColor = Color(color);
}

// 0x2dc918
Color *Widget::GetTxtColor()
{
    return &m_cTxtColor.m_Value;
}

// 0x2f6d80
void Widget::SetTxtColor(const Color &color)
{
    m_cTxtColor = Color(color);
}

// 0x2dc928
Color *Widget::GetColor()
{
    return &m_cColor.m_Value;
}

// 0x2dc920: not invalidated
void Widget::SetColor(const Color &color)
{
    m_cColor.m_Value = color;
}

// 0x3325a0
void Widget::SetCaptionId(String id)
{
    m_sCaptionId = id;
    OnResize();
}

// 0x2dcbd4
System::Reflection::nw_property_stringUTF8 *Widget::GetCaptionProperty()
{
    return &m_sCaption;
}

// 0x2dcbdc
System::Reflection::nw_property_string *Widget::GetCaptionPropertyId()
{
    return &m_sCaptionId;
}

// 0x2dc930
bool Widget::HasFocus()
{
    return this == Desktop::m_pInstance->GetFocus();
}

// 0x35beec
void Widget::SetFocus()
{
    Desktop::m_pInstance->SetFocus(this);
}

// 0x2dcb40
bool Widget::HasCapture()
{
    return this == Desktop::m_pInstance->GetCapture();
}

// 0x2dc968
bool Widget::CanReceiveFocus()
{
    return m_bCanReceiveFocus;
}

// 0x2dc960
void Widget::SetCanReceiveFocus(bool can)
{
    m_bCanReceiveFocus = can;
}

// 0x2dc970
bool Widget::CanReceiveInput()
{
    return m_bReceiveInput;
}

// 0x2dc978
void Widget::SetReceiveInput(bool receive)
{
    m_bReceiveInput = receive;
}

// 0x2dc9c8
bool Widget::CanEditText()
{
    return m_bCanEditText;
}

// 0x2dc980
Widget *Widget::GetContextMenu()
{
    return m_pContextMenu;
}

// 0x2dc988
void Widget::SetContextMenu(Widget *menu)
{
    m_pContextMenu = menu;
}

// 0x2dc9c0
int Widget::GetStyle()
{
    return m_iStyle;
}

// 0x2dc990
void Widget::SetStyle(const int &style)
{
    m_iStyle = style;
    OnStyleChanged(style);
}

// 0x2dcb08
bool Widget::IsModal()
{
    return m_bModal;
}

// 0x2dcb00
void Widget::SetModal(bool modal)
{
    m_bModal = modal;
}

// 0x2dcccc
int Widget::GetCursor()
{
    return m_iCursor;
}

// 0x2dccc4
void Widget::SetCursor(int cursor)
{
    m_iCursor = cursor;
}

// 0x2dcb10: the number of parents up the tree
int Widget::GetZLevel()
{
    int level = 0;
    for (Container *parent = GetParent(); parent != nullptr; parent = parent->GetParent()) {
        level = level + 1;
    }
    return level;
}

// 0x2dcb70: the widget itself or its nearest parent that is a Window
Container *Widget::GetParentWindow()
{
    Container *item = this;
    for (;;) {
        if (item->IsKindOf(Standard::Window::CD)) {
            return item;
        }
        if (item->GetParent() == nullptr) {
            return nullptr;
        }
        item = item->GetParent();
    }
}

// 0x2dccd4
bool Widget::IsMultiTouchEnable() const
{
    return m_MultiTouchEnable.m_iValue != 0;
}

// 0x2dcc34: at most every 51 milliseconds, while the pixels are valid
bool Widget::CanInvalidatePixelsNow()
{
    bool valid = m_bPixelsValid;
    if (valid) {
        long long now = NamcoWorksApi::Time::HighResTimer::GetClockValue(false);
        if ((unsigned long long)(now - m_nPixelsTime) < 0x33) {
            return false;
        }
        m_nPixelsTime = now;
        return valid;
    }
    return false;
}

// 0x347d58: the always on top widget children move to the end, in their order
void Widget::RearrangeAlwaysOnTop()
{
    Array<Widget *> onTop;
    for (int i = 0; i < m_Children.m_nCount; i++) {
        if (m_Children[i]->IsKindOf(CD)) {
            Widget *child = (Widget *)m_Children[i];
            if (child->m_Bits.Get(BIT_ALWAYS_ON_TOP)) {
                onTop.Add(child);
                if (-1 < i) {
                    m_Children.RemoveAt(i, 1);
                }
                i = i - 1;
            }
        }
    }
    for (int i = 0; i < onTop.m_nCount; i++) {
        Container *child = onTop[i];
        m_Children.Add(child);
    }
}

// 0x389880
DynamicLayout *Widget::CreateDynamicLayout()
{
    DynamicLayout *layout = (DynamicLayout *)m_pDynamicLayout.m_pObject;
    if (layout == nullptr) {
        layout = new DynamicLayout();
        AttachDynamicLayout(layout);
    }
    return layout;
}

// 0x3898e0: made when asked for and there is none, unless only an existing one is wanted
DynamicLayout *Widget::GetDynamicLayout(bool existing)
{
    if (!existing && m_pDynamicLayout.m_pObject == nullptr) {
        CreateDynamicLayout();
    }
    return (DynamicLayout *)m_pDynamicLayout.m_pObject;
}

// 0x389910: none is ignored; the widget owns it from then on
void Widget::AttachDynamicLayout(const DynamicLayout *layout)
{
    if (layout != nullptr) {
        m_pDynamicLayout.m_pObject = (nwObject *)layout;
        m_pDynamicLayout.m_pObjectClass = DynamicLayout::CD;
        m_pDynamicLayout.m_bOwnsObject = true;
        GetDynamicLayout(false)->AttachTo(this);
    }
}

// 0x389960
void Widget::ReattachDynamicLayout()
{
    if (GetDynamicLayout(true) != nullptr) {
        AttachDynamicLayout(GetDynamicLayout(false));
    }
}

// 0x2dcd68
void Widget::DestroyDynamicLayout()
{
    if (m_pDynamicLayout.m_pObject != nullptr) {
        delete m_pDynamicLayout.m_pObject;
        m_pDynamicLayout.m_pObject = nullptr;
    }
}

// 0x3899a4: the dynamic layout is attached again, so it takes the widget's current layout
void Widget::OnParentResized()
{
    if (GetDynamicLayout(true) != nullptr) {
        AttachDynamicLayout(GetDynamicLayout(false));
    }
}

// 0x3899a8
void Widget::SetDynamicLayoutUpdate()
{
    if (GetDynamicLayout(true) != nullptr) {
        GetDynamicLayout(false)->SetDirty();
    }
}

// 0x38c5fc
void Widget::UpdateDynamicLayoutObjectSize(int width, int height)
{
    if (GetDynamicLayout(true) != nullptr) {
        GetDynamicLayout(false)->UpdateAttachedObjectSize(width, height);
    }
}

// 0x3918d0
void Widget::ApplyDynamicLayout()
{
    if (GetDynamicLayout(true) != nullptr) {
        GetDynamicLayout(false)->UpdateLayout();
    }
}

} }
