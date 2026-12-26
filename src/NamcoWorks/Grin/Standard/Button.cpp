// NamcoWorks::Grin::Standard::Button, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Standard/Button.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/KeyBinding.h"
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/Grin/Layers/NineGridLayer.h"
#include "NamcoWorks/Grin/Layers/TextLayer.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Kernel/Root.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using System::Kernel::Root;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Rendering::Renderer;

ClassDesc *Button::CD;

// 0x3bceb4: takes multi-touch
Button::Button(const char *name) : LayeredWidget(name)
{
    Init(true);
    m_MultiTouchEnable = true;
}

// 0x3bd884: named LayeredWidget
Button::Button(bool layers) : LayeredWidget("LayeredWidget")
{
    Init(layers);
}

// 0x3bd838
void *Button::InstantiateClass()
{
    return new Button("Button");
}

// 0x2b3600
ClassDesc *Button::GetCD()
{
    return CD;
}

// 0x362ecc
bool Button::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355d08
bool Button::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b6f1c
Button::~Button()
{
    KeyBinding *shortcut = m_pShortcut;
    if (shortcut != nullptr) {
        delete shortcut;
        m_pShortcut = nullptr;
    }
}

// 0x3281f0
String Button::GetDescription()
{
    return String("GRIN Button");
}

// 0x3bc8f0: 100 by 40, white, the second system font, taking the focus. The states: the moves (3 to 8) go on to idle,
// disabled, focused, idle, idle and (showing the focused layers) activated-to-idle, with no time in them. With
// layers, each state is named and gets a nine-grid layer from the default skin and a caption layer; from the second on
// they are copies, the nine-grid in the state's colour and the caption the state's name.
void Button::Init(bool layers)
{
    SetCaption(StringUTF8("Button"));
    SetSize(100, 0x28);
    SetSystemFontIndex(1);
    m_bPressed = false;
    m_bCanReceiveFocus = true;
    m_bShowShadow = true;
    SetBkgColor(Color::WHITE);
    m_eDefaultAction = ACTION_NONE;
    LayeredWidget::DoAddProperties();
    _tStateRedir states[9];
    for (int i = 0; i != 9; i++) {
        states[i].m_uNextState = (unsigned int)i;
        states[i].m_uRedirect = 0;
        states[i].m_uExpireTime = 0;
    }
    states[3].m_uNextState = STATE_IDLE;
    states[4].m_uNextState = STATE_DISABLED;
    states[5].m_uNextState = STATE_FOCUSED;
    states[6].m_uNextState = STATE_IDLE;
    states[7].m_uNextState = STATE_ACTIVATED_TO_IDLE;
    states[7].m_uRedirect = STATE_FOCUSED;
    states[8].m_uNextState = STATE_IDLE;
    InitStateLayers(states, 9, 0);
    if (layers) {
        struct { unsigned int state; const char *name; Color colour; } names[9] = {
            {STATE_IDLE, "Idle", Color(Color::SLATE_GRAY)},
            {STATE_DISABLED, "Disabled", Color(Color::DARK_SLATE_GRAY)},
            {STATE_FOCUSED, "Focused", Color(Color::GREEN)},
            {STATE_DISABLED_TO_IDLE, "DisabledToIdle", Color(Color::YELLOW)},
            {STATE_IDLE_TO_DISABLED, "IdleToDisabled", Color(Color::MAGENTA)},
            {STATE_IDLE_TO_FOCUSED, "IdleToFocused", Color(Color::BLUE)},
            {STATE_ACTIVATED_TO_IDLE, "ActivatedToIdle", Color(Color::RED)},
            {STATE_FOCUSED_TO_ACTIVATED, "FocusedToActivated", Color(Color::CYAN)},
            {STATE_FOCUSED_TO_IDLE, "FocusedToIdle", Color(Color::DIM_GRAY)}};
        for (int i = 0; i != 9; i++) {
            StateLayers *state = CreateStateLayersAt(names[i].state);
            state->m_sState = String(names[i].name);
        }
        Layers::NineGridLayer *frame = new Layers::NineGridLayer();
        frame->SetImageName("");
        frame->SetTextureCoordinates(0xb, 0xc, 0x5f, 0x1e);
        frame->SetOffsets(0xc, 0xc, 0xb, 0xb);
        Layers::TextLayer *text = new Layers::TextLayer(nullptr);
        text->m_bIsDefaultTextLayer = true;
        for (int i = 0;;) {
            AddLayer(frame, names[i].state);
            AddLayer(text, names[i].state);
            i = i + 1;
            if (i == 9) {
                break;
            }
            frame = (Layers::NineGridLayer *)frame->Clone();
            Color colour(names[i].colour);
            frame->SetColor(colour);
            text = (Layers::TextLayer *)text->Clone();
            text->m_sCaption = names[i].name;
        }
    }
    m_pShortcut = new KeyBinding();
    SwitchToState(STATE_IDLE);
}

// 0x2ba8b0: activated-to-idle releases the button
unsigned int Button::NotifySwitchToState(unsigned int state)
{
    if (state == STATE_ACTIVATED_TO_IDLE) {
        OnRelease();
    }
    return state;
}

// 0x2de13c: not while a move is shown; disabled-to-idle only from disabled, idle-to-disabled never from it
void Button::trySwitchToState(unsigned int state)
{
    unsigned int current = m_uCurrentState;
    if (state == STATE_DISABLED_TO_IDLE) {
        if (current != STATE_DISABLED) {
            return;
        }
    } else if (state == STATE_IDLE_TO_DISABLED && current == STATE_DISABLED) {
        return;
    }
    if (current - 3 < 5) {
        return;
    }
    SwitchToState(state);
}

// 0x2de178
void Button::OnEnabled()
{
    unsigned int state;
    if (m_bEnabled.m_iValue == 0) {
        state = STATE_IDLE_TO_DISABLED;
    } else {
        state = STATE_DISABLED_TO_IDLE;
    }
    trySwitchToState(state);
}

// 0x2de190
bool Button::IsPressed()
{
    return m_bPressed;
}

// 0x2de198
void Button::SetPressed(bool pressed)
{
    m_bPressed = pressed;
}

// 0x2de1a0
void Button::ShowShadow(bool show)
{
    m_bShowShadow = show;
}

// 0x2de1a8
void Button::SetDefaultAction(ButtonAction_t action)
{
    m_eDefaultAction = action;
}

// 0x2de1b0
void Button::SetShortcut(int key, int modifier)
{
    m_pShortcut->Set(key, modifier);
}

// 0x391b88: the layered widget's
int Button::OnUpdate(long long ticks)
{
    return LayeredWidget::OnUpdate(ticks);
}

// 0x3934fc: the layered widget's
void Button::OnPaint(Renderer *renderer, Appearance *appearance)
{
    LayeredWidget::OnPaint(renderer, appearance);
}

// 0x38ac7c: drags are left to the parents. A press with the capture runs the press handlers and moves to
// idle-to-focused; let go there (or focused) moves to focused-to-activated; lost goes back to idle unpressed and
// broadcasts the loss. The touch leaving and coming back shows focused-to-idle and idle-to-focused.
bool Button::OnTouch(TouchOutputEvent *event)
{
    if (event->m_eType == 2) {
        return false;
    }
    if (event->m_eType == 0) {
        bool capture = HasCapture();
        if (capture) {
            m_OnPress.DoHandle(this);
            m_bPressed = true;
            trySwitchToState(STATE_IDLE_TO_FOCUSED);
            return capture;
        }
    }
    short type = event->m_eType;
    if (type == 1) {
        if (m_uCurrentState == STATE_IDLE_TO_FOCUSED || m_uCurrentState == STATE_FOCUSED) {
            SwitchToState(STATE_FOCUSED_TO_ACTIVATED);
            return true;
        }
    } else {
        if (type != 6) {
            if (type == 0x2a) {
                SwitchToState(STATE_FOCUSED_TO_IDLE);
            } else if (type == 0x2b) {
                SwitchToState(STATE_IDLE_TO_FOCUSED);
            }
            return Widget::OnTouch(event);
        }
        SwitchToState(STATE_IDLE);
        m_bPressed = false;
        if (Root::Events() != nullptr) {
            Root::Events()->BroadcastEvent(new WidgetEvent(this, WidgetEvent::EVENT_LOST_FOCUS, (long long)&m_uidName));
        }
    }
    return true;
}

// 0x38b4c8: the context menu, opened from the button
void Button::DoDefaultAction()
{
    if (m_eDefaultAction == ACTION_CONTEXT_MENU && GetContextMenu() != nullptr) {
        Desktop::m_pInstance->SetCapture(this);
        Desktop::m_pInstance->ShowContextMenu(true, false);
    }
}

// 0x38b52c: broadcasts that it was selected (8000), then the default action and the release handlers
void Button::OnRelease()
{
    if (Root::Events() != nullptr) {
        Root::Events()->BroadcastEvent(new WidgetEvent(this, WidgetEvent::EVENT_SELECTED, (long long)&m_uidName));
    }
    DoDefaultAction();
    m_OnRelease.DoHandle(this);
    m_bPressed = false;
}

} } }
