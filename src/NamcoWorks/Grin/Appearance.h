// NamcoWorks::Grin::Appearance (libfmk.so, arm64): the look of the user interface: its colours, its fonts, and the
// drawing of window and widget parts, most of them from nine-grid layers cut from one skin image. The base class draws
// nothing for many parts; the game's own appearances override those.
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorksApi/Types/Array.h"
#include "NamcoWorksApi/Types/Color.h"

namespace NamcoWorks { namespace System { namespace Rendering { class Renderer; } } }
namespace NamcoWorks { namespace System { namespace Importers { class Font; } } }

namespace NamcoWorks { namespace Grin {

class Widget;
namespace Layers { class NineGridLayer; }

class Appearance : public System::Reflection::nwObject
{
public:
    enum StyleFlags_t {
        STYLE_NONE = 0
    };

    NamcoWorksApi::Types::Color m_cStandardBkgColor;        // 0x0a: white
    NamcoWorksApi::Types::Color m_cStandardTxtColor;        // 0x0e: 64, 64, 64
    NamcoWorksApi::Types::Color m_cListBkgColor;            // 0x12: white
    NamcoWorksApi::Types::Color m_cListAlternateBkgColor;   // 0x16: 231, 239, 255
    NamcoWorksApi::Types::Color m_cListSeparatorColor;      // 0x1a: 230, 230, 230
    NamcoWorksApi::Types::Color m_cSelectionTxtColor;       // 0x1e: 240, 240, 240
    NamcoWorksApi::Types::Color m_cSelectionBkgColor;       // 0x22: 17, 137, 221
    NamcoWorksApi::Types::Color m_cSelectionLightColor;     // 0x26: 101, 191, 255
    NamcoWorksApi::Types::Color m_cDisabledColor;           // 0x2a: 210, 210, 210
    Layers::NineGridLayer *m_pGenericBackground;    // 0x30
    Layers::NineGridLayer *m_pPointerArrow;         // 0x38
    Layers::NineGridLayer *m_pResizeIcon;           // 0x40
    Layers::NineGridLayer *m_pMoveIcon;             // 0x48
    Layers::NineGridLayer *m_pCtxMenuIcon;          // 0x50
    Layers::NineGridLayer *m_pLock;                 // 0x58
    Layers::NineGridLayer *m_pHidden;               // 0x60
    Layers::NineGridLayer *m_pPlusIcon;             // 0x68: never made here
    Layers::NineGridLayer *m_pMinusIcon;            // 0x70: never made here
    Layers::NineGridLayer *m_pWindowBackground;     // 0x78
    Layers::NineGridLayer *m_pWidgetBackground;     // 0x80
    Layers::NineGridLayer *m_pTransparency;         // 0x88: "default.png"
    Layers::NineGridLayer *m_pDesktopBackground;    // 0x90
    Layers::NineGridLayer *m_pWindowGlow;           // 0x98
    Layers::NineGridLayer *m_pWidgetGlow;           // 0xa0
    Layers::NineGridLayer *m_pFrameBorder;          // 0xa8
    Layers::NineGridLayer *m_pFrameBackground;      // 0xb0
    Layers::NineGridLayer *m_pMenuArrow;            // 0xb8: points left
    Layers::NineGridLayer *m_pRoundDot;             // 0xc0
    Layers::NineGridLayer *m_pRoundDotOn;           // 0xc8: never made here
    Layers::NineGridLayer *m_pGrinLoading;          // 0xd0
    Layers::NineGridLayer *m_pGrinLoading2;         // 0xd8: made like the one before and never drawn
    NamcoWorksApi::Types::Array<System::Importers::Font *> m_Fonts;    // 0xe0: 14, by index
    Widget *m_pCreator;     // 0x110: the widget that made the appearance

    static System::Reflection::ClassDesc *CD;

    Appearance();
    explicit Appearance(System::Reflection::nwObject *creator);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Appearance() override;
    NamcoWorksApi::Types::String GetDescription() override;

    virtual void InitFont(int index, const char *name, System::IO::FileType_t type);                 // 0x080
    virtual System::Importers::Font *GetFont(int index);                                              // 0x088
    virtual void DrawWindowBorder(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f);     // 0x090
    virtual void DrawWindowBackground(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f); // 0x098
    virtual void DrawWindowTitleBar(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f);   // 0x0a0
    virtual void DrawWidgetBorder(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f);     // 0x0a8
    virtual void DrawWidgetBackground(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f); // 0x0b0
    virtual void DrawSeparatorHorizontal(System::Rendering::Renderer *r, int x, int y, int w, StyleFlags_t f);     // 0x0b8
    virtual void DrawSeparatorVertical(System::Rendering::Renderer *r, int x, int y, int h, StyleFlags_t f); // 0x0c0
    virtual void DrawScrollBarHorizontal(System::Rendering::Renderer *r, int x, int y, int w, int h, int position, int size, StyleFlags_t f);  // 0x0c8
    virtual void DrawScrollBarVertical(System::Rendering::Renderer *r, int x, int y, int h, int position, int size, StyleFlags_t f);  // 0x0d0
    virtual void DrawWidgetGlow(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f); // 0x0d8
    virtual void DrawWindowGlow(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f); // 0x0e0
    virtual void DrawRoundDot(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f, bool on,
                              Layers::NineGridLayer *dot, Layers::NineGridLayer *ring);                    // 0x0e8
    virtual void DrawMenuBorder(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f); // 0x0f0
    virtual void DrawMenuBackground(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f);   // 0x0f8
    virtual void DrawMenuItem(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f);   // 0x100
    virtual void DrawCheckBoxBackground(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f);   // 0x108
    virtual void DrawCheckBox(System::Rendering::Renderer *r, int x, int y, StyleFlags_t f);                 // 0x110
    virtual void DrawCheckBoxCheck(System::Rendering::Renderer *r, int x, int y, StyleFlags_t f);            // 0x118
    virtual void DrawRadioBackground(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f);  // 0x120
    virtual void DrawRadioCircle(System::Rendering::Renderer *r, int x, int y, int size, StyleFlags_t f);    // 0x128
    virtual void DrawRadioDot(System::Rendering::Renderer *r, int x, int y, int size, StyleFlags_t f);       // 0x130
    virtual void DrawComboBoxBackground(System::Rendering::Renderer *r, int x, int y, int w, int h, StyleFlags_t f);   // 0x138
    virtual void DrawSliderLineHorizontal(System::Rendering::Renderer *r, int x, int y, int w, StyleFlags_t f);    // 0x140
    virtual void DrawSliderLineVertical(System::Rendering::Renderer *r, int x, int y, int h, StyleFlags_t f);// 0x148
    virtual void DrawSliderDot(System::Rendering::Renderer *r, int x, int y, StyleFlags_t f);                // 0x150
    virtual void DrawDesktopBackground(System::Rendering::Renderer *r, int x, int y, int w, int h);          // 0x158
    virtual void DrawTransparencyBackground(System::Rendering::Renderer *r, int x, int y, int w, int h, float alpha);  // 0x160
    virtual void DrawFrameBorder(System::Rendering::Renderer *r, int x, int y, int w, int h);                // 0x168
    virtual void DrawFrameBackground(System::Rendering::Renderer *r, int x, int y, int w, int h);            // 0x170
    virtual void DrawGrinLogo(System::Rendering::Renderer *r, int x, int y, int w, int h);                   // 0x178
    virtual void DrawGrinLoading(System::Rendering::Renderer *r, int x, int y, int w, int h, int step);      // 0x180
    virtual void DrawGridBackground(System::Rendering::Renderer *r, int x, int y, int w, int h, int size);   // 0x188
    virtual int GetScrollBarSize();                                                                           // 0x190
    virtual bool AutoHideScrollBar();                                                                         // 0x198
    virtual void DrawPointerArrow(System::Rendering::Renderer *r, int x, int y, int w, int h);               // 0x1a0
    virtual void DrawMenuArrow(System::Rendering::Renderer *r, int x, int y, int w, int h, bool left, bool right, bool up, bool down);  // 0x1a8
    virtual void DrawMenuCheck(System::Rendering::Renderer *r, int x, int y, int w, int h);                  // 0x1b0
    virtual void DrawCheckBox(System::Rendering::Renderer *r, int x, int y, int w, int h);                   // 0x1b8
    virtual void DrawLock(System::Rendering::Renderer *r, int x, int y, int size);                           // 0x1c0
    virtual void DrawHidden(System::Rendering::Renderer *r, int x, int y, int size);                         // 0x1c8
    virtual void DrawMinusIcon(System::Rendering::Renderer *r, int x, int y, int size);                      // 0x1d0
    virtual void DrawPlusIcon(System::Rendering::Renderer *r, int x, int y, int size);                       // 0x1d8
    virtual void DrawScaledText(System::Rendering::Renderer *r, System::Importers::Font *font, const float &scale,
                                NamcoWorksApi::Types::StringUTF8 &text, const int &x, const int &y);         // 0x1e0
    virtual void DrawGenericBackground(System::Rendering::Renderer *r, int x, int y, int w, int h);          // 0x1e8
    virtual void DrawResizeIcon(System::Rendering::Renderer *r, int x, int y);                               // 0x1f0
    virtual void DrawMoveIcon(System::Rendering::Renderer *r, int x, int y);                                 // 0x1f8
    virtual void DrawCtxMenuIcon(System::Rendering::Renderer *r, int x, int y);                              // 0x200
    virtual NamcoWorksApi::Types::Color GetInfoBoxColor();                                                   // 0x208

    void Init();
    void InitFonts();
    void DeleteFonts();
    void InitLayers(NamcoWorksApi::Types::String image);
    void DeleteInternalLayers();
    static System::Importers::Font *_GetFontByName(const char *name);
    void DrawText(System::Rendering::Renderer *r, System::Importers::Font *font, int x, int y,
                  NamcoWorksApi::Types::String &text, StyleFlags_t f);
    void DrawRoundedScrollBar(System::Rendering::Renderer *r, int x, int y, int w, int h);
    NamcoWorksApi::Types::Color GetListBkgColor();
    NamcoWorksApi::Types::Color GetListAlternateBkgColor();
    NamcoWorksApi::Types::Color GetListSeparatorColor();
    NamcoWorksApi::Types::Color GetSelectionTxtColor();
    NamcoWorksApi::Types::Color GetSelectionBkgColor();
    NamcoWorksApi::Types::Color GetSelectionLightColor();
    NamcoWorksApi::Types::Color GetDisabledColor();
    NamcoWorksApi::Types::Color GetStandardBkgColor();
    NamcoWorksApi::Types::Color GetStandardTxtColor();
    void SetCreator(System::Reflection::nwObject *creator);
    Widget *GetCreator();
};

} }
