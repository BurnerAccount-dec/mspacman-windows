// NamcoWorks::Grin::Standard::Button (libfmk.so, arm64): a layered widget with nine states (idle, disabled, focused
// and the moves between them). A press moves it to idle-to-focused; let go there it moves on to activated-to-idle,
// which releases it: it broadcasts that it was selected and runs its default action (a context menu) and handlers.
#pragma once
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/System/Events/EventHandlers.h"

namespace NamcoWorks { namespace Grin {

class KeyBinding;

namespace Standard {

class Button : public LayeredWidget
{
public:
    enum ButtonAction_t : int {
        ACTION_NONE = 0,
        ACTION_CONTEXT_MENU = 1     // the context menu opens when the button is released
    };

    // the states
    enum {
        STATE_IDLE = 0,
        STATE_DISABLED = 1,
        STATE_FOCUSED = 2,
        STATE_DISABLED_TO_IDLE = 3,
        STATE_IDLE_TO_DISABLED = 4,
        STATE_IDLE_TO_FOCUSED = 5,
        STATE_ACTIVATED_TO_IDLE = 6,
        STATE_FOCUSED_TO_ACTIVATED = 7,
        STATE_FOCUSED_TO_IDLE = 8
    };

    bool m_bShowShadow;                         // 0x5c4: not read by the library
    bool m_bPressed;                            // 0x5c5
    ButtonAction_t m_eDefaultAction;            // 0x5c8
    KeyBinding *m_pShortcut;                    // 0x5d0: not checked by the library
    System::Events::EventHandlers m_OnRelease;  // 0x5d8: called with the button when it is released
    System::Events::EventHandlers m_OnPress;    // 0x608: called with the button when it is pressed

    static System::Reflection::ClassDesc *CD;

    Button(const char *name);
    Button(bool layers);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Button() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnEnabled() override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    unsigned int NotifySwitchToState(unsigned int state) override;
    virtual void OnRelease();                                                           // 0x250

    void Init(bool layers);
    void trySwitchToState(unsigned int state);
    void DoDefaultAction();
    bool IsPressed();
    void SetPressed(bool pressed);
    void ShowShadow(bool show);
    void SetDefaultAction(ButtonAction_t action);
    void SetShortcut(int key, int modifier);
};

} } }
