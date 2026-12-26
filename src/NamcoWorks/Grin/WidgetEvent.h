// NamcoWorks::Grin::WidgetEvent (libfmk.so, arm64): an event a widget broadcasts. The sender is the widget, the first
// parameter what happened (one of the codes below), the second an nwUID when there is one.
#pragma once
#include "NamcoWorks/System/Events/EventDispatcher.h"

namespace NamcoWorks { namespace Grin {

class Widget;
class nwUID;

class WidgetEvent : public System::Events::GenericEvent
{
public:
    enum {
        EVENT_SELECTED = 8000,
        EVENT_CLOSED = 9000,
        EVENT_CAPTION_CHANGED = 8010,
        EVENT_LOST_FOCUS = 100001
    };

    static System::Reflection::ClassDesc *CD;

    WidgetEvent();
    WidgetEvent(void *sender, long long event, long long param);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~WidgetEvent() override;

    static bool IsSelected(WidgetEvent *event, Widget *widget);
    static bool IsSelected(WidgetEvent *event, Widget *widget, char *id);
    static bool HasChangedCaption(WidgetEvent *event, Widget *widget);
    static bool HasLostFocus(WidgetEvent *event, void *widget);
};

} }
