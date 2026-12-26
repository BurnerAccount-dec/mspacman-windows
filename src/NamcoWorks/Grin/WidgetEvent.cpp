// NamcoWorks::Grin::WidgetEvent, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/Grin/nwUID.h"
#include <stdint.h>

namespace NamcoWorks { namespace Grin {

using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;

ClassDesc *WidgetEvent::CD;

// 0x35a7f0
WidgetEvent::WidgetEvent()
{
}

// 0x35b3a8
WidgetEvent::WidgetEvent(void *sender, long long event, long long param)
    : GenericEvent(sender, (void *)(intptr_t)event, (void *)(intptr_t)param)
{
}

// 0x35a81c
void *WidgetEvent::InstantiateClass()
{
    return new WidgetEvent();
}

// 0x2b349c
ClassDesc *WidgetEvent::GetCD()
{
    return CD;
}

// 0x3579d4
bool WidgetEvent::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35798c
bool WidgetEvent::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35eca4
WidgetEvent::~WidgetEvent()
{
}

// 0x2dcce4
bool WidgetEvent::IsSelected(WidgetEvent *event, Widget *widget)
{
    if (event == nullptr) {
        return false;
    }
    if (event->m_pSender != (void *)widget) {
        return false;
    }
    return (long long)(intptr_t)event->m_pParam1 == EVENT_SELECTED;
}

// 0x316e2c: and the event's ID is the one given
bool WidgetEvent::IsSelected(WidgetEvent *event, Widget *widget, char *id)
{
    if (IsSelected(event, widget) && event->m_pParam2 != nullptr) {
        return ((nwUID *)event->m_pParam2)->Equals(id);
    }
    return false;
}

// 0x2dcd14
bool WidgetEvent::HasChangedCaption(WidgetEvent *event, Widget *widget)
{
    if (event->m_pSender != (void *)widget) {
        return false;
    }
    return (long long)(intptr_t)event->m_pParam1 == EVENT_CAPTION_CHANGED;
}

// 0x2dcd3c
bool WidgetEvent::HasLostFocus(WidgetEvent *event, void *widget)
{
    if (event->m_pSender != widget) {
        return false;
    }
    return (long long)(intptr_t)event->m_pParam1 == EVENT_LOST_FOCUS;
}

} }
