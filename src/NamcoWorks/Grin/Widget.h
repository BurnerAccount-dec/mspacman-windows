// NamcoWorks::Grin::Widget (libfmk.so, arm64): the base of every on-screen element. A widget has a layout in its
// parent's client area (its own client area is inside its client offsets), colours, a font, an appearance it shares
// with its children, an optional dynamic layout and gradient fill, and an elastic scroller. It is also an IScrollable.
#pragma once
#include "NamcoWorks/Grin/GrinItem.h"
#include "NamcoWorks/Grin/ElasticScroller.h"

namespace NamcoWorks { namespace System { namespace Importers { class Font; class ImageData; } } }

namespace NamcoWorks { namespace Grin {

class DynamicLayout;
class Appearance;
namespace Layers { class Layer; }

// What can be scrolled. The game's class has no members and no code of its own.
class IScrollable
{
public:
    virtual ~IScrollable() {}
    virtual bool IsScrollable(ScrollDirection_t direction) const = 0;
    virtual bool IsScrolling() const = 0;
    virtual void ScrollManual(float dx, float dy, bool stop) = 0;
    virtual void ScrollInertial(float speedX, float speedY) = 0;
    virtual void StopScrolling() = 0;
    virtual void ScrollBounceBack() = 0;
    virtual void SetScrollStyle(ScrollStyle_t style) = 0;
    virtual void SetScrollElasticity(int x, int y) = 0;
};

class Widget : public GrinItem, public IScrollable
{
public:
    enum {
        BIT_MOVABLE = 0,        // in m_Bits: dragged with a touch (with BIT_MOVABLE2)
        BIT_MOVABLE2 = 2,
        BIT_ALWAYS_ON_TOP = 3   // painted after its other siblings (the desktop sets it on modal widgets)
    };

    bool m_bModal;                                          // 0x1e0
    int m_iCursor;                                          // 0x1e4
    int m_i1e8;                                             // 0x1e8: 1; not read by the code rewritten so far
    bool m_b1ec;                                            // 0x1ec: set by HyperLink (and ComboBox2), never read; not set by the game's constructor: 0 here
    System::Reflection::nw_property_int m_iSystemFontIndex; // 0x1f0: the appearance's font to use when there is no own font
    bool m_bCanReceiveFocus;                                // 0x208
    bool m_bCanEditText;                                    // 0x209
    bool m_bPaintBackground;                                // 0x20a: fill with the background colour (when it is not transparent)
    bool m_bReceiveInput;                                   // 0x20b: true
    NamcoWorksApi::Types::nwRectT<int> m_Layout;            // 0x20c: in the parent's client area
    NamcoWorksApi::Types::nwRectT<int> m_ClientOffsets;     // 0x21c: left, top, right, bottom
    NamcoWorksApi::Types::nwRectT<int> m_LastSize;          // 0x22c: the size last set
    int m_iMinWidth;                                        // 0x23c
    int m_iMinHeight;                                       // 0x240
    Appearance *m_pAppearance;                              // 0x248
    System::Importers::Font *m_pFont;                       // 0x250: the widget's own font
    System::Reflection::nw_property_color m_cBkgColor;      // 0x258: transparent
    System::Reflection::nw_property_color m_cTxtColor;      // 0x270: 70, 70, 70
    System::Reflection::nw_property_color m_cColor;         // 0x288: white; multiplies everything painted
    System::Reflection::nw_property_color m_cColor2a0;      // 0x2a0: not used by the code rewritten so far
    System::Reflection::nw_property_object m_pDynamicLayout;    // 0x2b8
    System::Reflection::nw_property_bool m_MultiTouchEnable;    // 0x2e8: No
    System::Reflection::nw_property_string m_sCaptionId;    // 0x310: the text ID the caption comes from
    bool m_bCaptionChanged;                                 // 0x358
    ElasticScroller *m_pScroller;                           // 0x360
    Widget *m_pContextMenu;                                 // 0x368
    int m_iStyle;                                           // 0x370
    System::Importers::ImageData *m_pPrerendered;           // 0x378: the widget drawn once into a texture, drawn instead
    bool m_bPixelsValid;                                    // 0x380
    long long m_nPixelsTime;                                // 0x388
    System::Events::EventHandlers m_OnResize;               // 0x390
    System::Events::EventHandlers m_OnContextMenu;          // 0x3c0: a touch held
    System::Reflection::nw_property_string m_sParentName;   // 0x3f0: read only
    System::Reflection::nw_property_int m_iPositionX;       // 0x438: "Left"
    System::Reflection::nw_property_int m_iPositionY;       // 0x450: "Top"
    System::Reflection::nw_property_int m_iPositionWidth;   // 0x468: "Width"
    System::Reflection::nw_property_int m_iPositionHeight;  // 0x480: "Height"
    System::Reflection::nw_property_resource m_sFontName;   // 0x498: a font file
    System::Reflection::nw_property_int m_iFontLetterSpacing;   // 0x4e0: the font's, once it is known
    System::Reflection::nw_property_int m_iFontSize;        // 0x4f8: -1; the font's height scaled by the device's font scaling, once known
    System::Reflection::nw_property_object m_pFillMode;     // 0x510: "Gradient", a GradientFill

    static System::Reflection::ClassDesc *CD;

    Widget(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Widget() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    void OnDeserialized() override;
    void DoAddProperties() override;
    void OnParentChanged(Container *oldParent) override;
    int OnUpdate(long long ticks) override;
    void Enable(bool enable) override;
    bool OnTouch(TouchOutputEvent *event) override;
    bool OnAccelerometer() override;
    void OnCaptionChanged() override;
    void Paint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPrePaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPostPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void Show(bool show) override;
    void Hide() override;
    bool PerformHitTest(const int &x, const int &y) override;
    bool PerformHitTest(NamcoWorksApi::Types::nwRectT<int> &rect) override;
    bool DoTouchEvent(TouchOutputEvent *event) override;
    bool DoAccelerometerEvent() override;
    virtual void OnResize();                                                            // 0x160
    virtual void OnAppearanceChanged(Appearance *previous);                             // 0x168
    virtual void OnStyleChanged(const int &style);                                      // 0x170
    virtual void OnMeasureScrollBars(NamcoWorksApi::Types::nwRectT<int> &a, NamcoWorksApi::Types::nwRectT<int> &b); // 0x178
    virtual bool OnTouchScrollBars(TouchOutputEvent *event);                            // 0x180
    virtual void OnParentResized();                                                     // 0x188
    virtual void SetLayout(const NamcoWorksApi::Types::nwRectT<int> &layout);           // 0x190
    virtual void SetLayout(int x, int y, int width, int height);                        // 0x198
    virtual void GetTextCursorPosAndSize(System::Rendering::Renderer *renderer, Appearance *appearance, int &x, int &y, int &height);  // 0x1a0
    virtual void ComputeSize(NamcoWorksApi::Types::nwRectT<int> &size);                 // 0x1a8
    virtual void Activate();                                                            // 0x1b0
    virtual void OnWidgetDropped(Widget *widget);                                       // 0x1b8
    virtual void InvalidatePixels();                                                    // 0x1c0
    virtual void SetFont(System::Importers::Font *font);                                // 0x1c8
    bool IsScrollable(ScrollDirection_t direction) const override;                      // 0x1d0
    bool IsScrolling() const override;                                                  // 0x1d8
    void ScrollManual(float dx, float dy, bool stop) override;                          // 0x1e0
    void ScrollInertial(float speedX, float speedY) override;                           // 0x1e8
    virtual void ScrollToTarget(float offsetX, float offsetY, float speedX, float speedY);  // 0x1f0
    virtual bool ScrollToTarget(float offsetX, float offsetY, float speedX, float speedY, float targetX, float targetY);  // 0x1f8
    void StopScrolling() override;                                                      // 0x200
    void ScrollBounceBack() override;                                                   // 0x208
    void SetScrollStyle(ScrollStyle_t style) override;                                  // 0x210
    void SetScrollElasticity(int x, int y) override;                                    // 0x218
    virtual void SetScrollOffset(int x, int y);                                         // 0x220
    virtual bool PrepareWidgetForRenderToTexture(bool prepare);                         // 0x228
    virtual int GetScrollOffsetX();                                                     // 0x230
    virtual int GetScrollOffsetY();                                                     // 0x238
    virtual void RefreshScrollArea();                                                   // 0x240

    void SetPosition(int x, int y);
    void SetSize(int width, int height);
    void SetClientSize(const int &width, const int &height);
    void SetClientOffsets(const int &left, const int &top, const int &right, const int &bottom);
    void SetMinimumSize(int width, int height);
    void FitToParent();
    void AutosizeToChildren();
    NamcoWorksApi::Types::nwRectT<int> GetLayout(Widget *relativeTo);
    NamcoWorksApi::Types::nwRectT<int> GetClientRect();
    NamcoWorksApi::Types::nwRectT<int> GetAbsoluteLayout();
    NamcoWorksApi::Types::nwRectT<int> GetAbsoluteClientLayout();
    void GetAbsolutePosition(int &x, int &y);
    bool IsClippedY(int y);
    Appearance *GetAppearance();
    void SetAppearance(Appearance *appearance);
    System::Importers::Font *GetFont();
    int GetFontSize();
    void SetFontSize(const int &size);
    void SetSystemFontIndex(int index);
    NamcoWorksApi::Types::Color *GetBkgColor();
    void SetBkgColor(const NamcoWorksApi::Types::Color &color);
    NamcoWorksApi::Types::Color *GetTxtColor();
    void SetTxtColor(const NamcoWorksApi::Types::Color &color);
    NamcoWorksApi::Types::Color *GetColor();
    void SetColor(const NamcoWorksApi::Types::Color &color);
    void SetCaptionId(NamcoWorksApi::Types::String id);
    System::Reflection::nw_property_stringUTF8 *GetCaptionProperty();
    System::Reflection::nw_property_string *GetCaptionPropertyId();
    bool HasFocus();
    void SetFocus();
    bool HasCapture();
    bool CanReceiveFocus();
    void SetCanReceiveFocus(bool can);
    bool CanReceiveInput();
    void SetReceiveInput(bool receive);
    bool CanEditText();
    Widget *GetContextMenu();
    void SetContextMenu(Widget *menu);
    int GetStyle();
    void SetStyle(const int &style);
    bool IsModal();
    void SetModal(bool modal);
    int GetCursor();
    void SetCursor(int cursor);
    int GetZLevel();
    Container *GetParentWindow();
    bool IsMultiTouchEnable() const;
    bool CanInvalidatePixelsNow();
    void RearrangeAlwaysOnTop();
    DynamicLayout *CreateDynamicLayout();
    DynamicLayout *GetDynamicLayout(bool existing);
    void AttachDynamicLayout(const DynamicLayout *layout);
    void ReattachDynamicLayout();
    void DestroyDynamicLayout();
    void SetDynamicLayoutUpdate();
    void UpdateDynamicLayoutObjectSize(int width, int height);
    void ApplyDynamicLayout();

    // Modifiers: the keyboard keys held, for key input
    struct Modifiers {
        static bool Space;      // 0x5be148
        static bool CapsLock;   // 0x5be149
        static bool Shift;      // 0x5be14a
        static bool Alt;        // 0x5be14b
        static bool Control;    // 0x5be14c
    };
};

} }
