// NamcoWorks::Grin::Standard::Window (libfmk.so, arm64): a framed window: a background, a title bar with the caption
// and a hide button, a menu button, and a shadow, drawn from its layers when it has them or by the appearance. Its
// flags give it handles for moving and resizing it; closing it broadcasts the code given.
#pragma once
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/System/Events/EventHandlers.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

class SizeWidget;

class Window : public LayeredWidget
{
public:
    NamcoWorksApi::Types::nwRectT<int> m_HideButton;        // 0x5c4: where the hide button was drawn
    NamcoWorksApi::Types::nwRectT<int> m_MenuButton;        // 0x5d4: where the menu button was drawn
    bool m_bCentered;                                       // 0x5e4: kept in the middle of its parent
    SizeWidget *m_pResizeWidget;                            // 0x5e8: with flag 1
    SizeWidget *m_pMoveWidget;                              // 0x5f0: with flag 0
    int m_iTitleHeight;                                     // 0x5f8: the client area was last set for it
    System::Events::EventHandlers m_OnActivate;             // 0x600

    static System::Reflection::ClassDesc *CD;

    Window(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Window() override;
    NamcoWorksApi::Types::String GetDescription() override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPrePaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPostPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnParentResized() override;
    void Activate() override;
    virtual void OnBackButtonPressed();                                                 // 0x250
    virtual void Close(int code);                                                       // 0x258

    bool IsFrontWindow();
    void InitWidgets();
    void DrawHideButton(System::Rendering::Renderer *renderer, Appearance *appearance, int size);
    void Center();
};

} } }
