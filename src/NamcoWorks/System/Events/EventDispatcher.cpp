// NamcoWorks::System::Events, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/System/Events/EventDispatcher.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"

namespace NamcoWorks { namespace System { namespace Events {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Threads::KrnThreadManager;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;

long long GenericEvent::iEventCounter;
ClassDesc *GenericEvent::CD;
ClassDesc *EventDispatcher::CD;

// ---------------------------------------------------------------- GenericEvent

// 0x35a754
GenericEvent::GenericEvent()
{
    m_pSender = nullptr;
    m_pParam1 = nullptr;
    m_pParam2 = nullptr;
    m_StatusFlags = 0;
    m_pNext = nullptr;
    m_iEventID = iEventCounter;
    iEventCounter = iEventCounter + 1;
}

// 0x35abfc
GenericEvent::GenericEvent(void *sender, void *param1)
{
    m_pSender = sender;
    m_pParam1 = param1;
    m_pParam2 = nullptr;
    m_pNext = nullptr;
    m_StatusFlags = 0;
    m_iEventID = iEventCounter;
    iEventCounter = iEventCounter + 1;
}

// 0x35b338
GenericEvent::GenericEvent(void *sender, void *param1, void *param2)
{
    m_pSender = sender;
    m_pParam1 = param1;
    m_pParam2 = param2;
    m_StatusFlags = 0;
    m_pNext = nullptr;
    m_iEventID = iEventCounter;
    iEventCounter = iEventCounter + 1;
}

GenericEvent::~GenericEvent()
{
}

// 0x35a7ac
void *GenericEvent::InstantiateClass()
{
    return new GenericEvent();
}

// 0x2b1fd8
ClassDesc *GenericEvent::GetCD()
{
    return CD;
}

// 0x361198
bool GenericEvent::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3595b8
bool GenericEvent::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x329530
String GenericEvent::GetDescription()
{
    return String("Generic Event");
}

// 0x2f829c
long long GenericEvent::GetEventID()
{
    return m_iEventID;
}

// 0x2f82a4
void GenericEvent::SetStatusFlag(EventStatusFlags_t flag, bool set)
{
    unsigned int flags = m_StatusFlags & ~(unsigned int)flag;
    if (set)
        flags = (unsigned int)flag | m_StatusFlags;
    m_StatusFlags = flags;
}

// 0x2f82c4
bool GenericEvent::GetStatusFlag(EventStatusFlags_t flag)
{
    return ((unsigned int)flag & m_StatusFlags) != 0;
}

// 0x2f82d4
void GenericEvent::SetNextEvent(GenericEvent *next)
{
    m_pNext = next;
}

// 0x2f82dc
GenericEvent *GenericEvent::GetNextEvent()
{
    return m_pNext;
}

// ---------------------------------------------------------------- EventDispatcher

// 0x2f8234
EventDispatcher::EventDispatcher()
{
    m_pEvents = nullptr;
    m_pNewEvents = nullptr;
    m_pLastNewEvent = nullptr;
    m_bDeleting = false;
}

// 0x2f8258
void *EventDispatcher::InstantiateClass()
{
    return new EventDispatcher();
}

// 0x2b3298
ClassDesc *EventDispatcher::GetCD()
{
    return CD;
}

// 0x36121c
bool EventDispatcher::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3611d4
bool EventDispatcher::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

EventDispatcher::~EventDispatcher()
{
    DeleteList(m_pNewEvents);
    DeleteList(m_pEvents);
}

// while it deletes, deleted senders do not mark events (RemoveFromSender checks m_bDeleting)
// 0x2f8314
void EventDispatcher::DeleteList(GenericEvent *first)
{
    m_bDeleting = true;
    while (first != nullptr) {
        GenericEvent *next = first->GetNextEvent();
        delete first;
        first = next;
    }
    m_bDeleting = false;
}

// 0x2f82e4
long long EventDispatcher::GetEventsCount()
{
    int count = 0;
    for (GenericEvent *event = m_pEvents; event != nullptr; event = event->GetNextEvent())
        count++;
    return (long long)count;
}

// Queued for the next frame. Without the thread manager module nothing is queued, and the event is not deleted.
// 0x3319ac
void EventDispatcher::BroadcastEvent(GenericEvent *event)
{
    KrnThreadManager *threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr) {
        threads->EnterCriticalSection(String("EventDispatcherMutex"));
        if (m_pNewEvents == nullptr)
            m_pNewEvents = event;
        else
            m_pLastNewEvent->SetNextEvent(event);
        m_pLastNewEvent = event;
        threads->LeaveCriticalSection(String("EventDispatcherMutex"));
    }
}

// The events of the frame before are deleted; this frame's become readable
// 0x331aa8
void EventDispatcher::SwapLists()
{
    KrnThreadManager *threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr)
        threads->EnterCriticalSection(String("EventDispatcherMutex"));
    DeleteList(m_pEvents);
    m_pLastNewEvent = nullptr;
    m_pEvents = m_pNewEvents;
    m_pNewEvents = nullptr;
    threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr)
        threads->LeaveCriticalSection(String("EventDispatcherMutex"));
}

// 0x331ba4
int EventDispatcher::Update()
{
    SwapLists();
    return 0;
}

// The next readable event of that kind not handled, not from a deleted sender, and from the process that is running
// (or with either of them 0)
// 0x2ff54c
GenericEvent *EventDispatcher::GetNextEvent(GenericEvent *after, ClassDesc *kind)
{
    int process = Kernel::Root::GetCurrentTimesliceProcess();
    GenericEvent *event;
    if (after != nullptr) {
        event = after->GetNextEvent();
    } else {
        event = m_pEvents;
    }
    while (event != nullptr) {
        bool skip = event->GetStatusFlag(GenericEvent::STATUS_HANDLED) ||
                    event->GetStatusFlag(GenericEvent::STATUS_SENDER_DELETED);
        if (!skip) {
            int owner = event->GetOwnerProcess();
            if (process != owner && process != 0 && event->GetOwnerProcess() != 0)
                skip = true;
        }
        if (!skip && event->IsKindOf(kind))
            return event;
        event = event->GetNextEvent();
    }
    return nullptr;
}

// 0x2ff618
GenericEvent *EventDispatcher::GetFirstEvent(ClassDesc *kind)
{
    return GetNextEvent(nullptr, kind);
}

// 0x2ff624
GenericEvent *EventDispatcher::GetEvent(ClassDesc *kind, void *sender)
{
    GenericEvent *event;
    for (event = GetFirstEvent(kind); event != nullptr && event->m_pSender != sender; event = GetNextEvent(event, kind)) {
    }
    return event;
}

// Called by nwObject's destructor: the object's events in both lists are marked as from a deleted sender
// 0x331bc0
void EventDispatcher::RemoveFromSender(void *sender)
{
    if (m_bDeleting)
        return;
    KrnThreadManager *threads = KrnThreadManager::KernelModuleInstance();
    if (threads == nullptr)
        return;
    threads->EnterCriticalSection(String("EventDispatcherMutex"));
    for (GenericEvent *event = m_pNewEvents; event != nullptr; event = event->GetNextEvent()) {
        if (event->m_pSender == sender)
            event->SetStatusFlag(GenericEvent::STATUS_SENDER_DELETED, true);
    }
    for (GenericEvent *event = m_pEvents; event != nullptr; event = event->GetNextEvent()) {
        if (event->m_pSender == sender)
            event->SetStatusFlag(GenericEvent::STATUS_SENDER_DELETED, true);
    }
    threads->LeaveCriticalSection(String("EventDispatcherMutex"));
}

} } }
