// NamcoWorks::System::Events: GenericEvent and EventDispatcher (libfmk.so, arm64).
// Events broadcast during a kernel frame are queued and become readable on the next frame, when the dispatcher swaps
// its lists and deletes the events of the frame before.
// EventDispatcher is registered as an nwObject but is not one in the game: it has its own five-entry vtable.
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"

namespace NamcoWorks { namespace System { namespace Events {

class GenericEvent : public Reflection::nwObject
{
public:
    enum EventStatusFlags_t {
        STATUS_HANDLED = 1,         // skipped by the dispatcher's searches
        STATUS_SENDER_DELETED = 2   // the sender was deleted; skipped as well
    };

    long long m_iEventID;           // 0x10: from iEventCounter
    void *m_pSender;                // 0x18
    void *m_pParam1;                // 0x20
    void *m_pParam2;                // 0x28
    GenericEvent *m_pNext;          // 0x30
    unsigned int m_StatusFlags;     // 0x38

    static long long iEventCounter;
    static Reflection::ClassDesc *CD;

    GenericEvent();
    GenericEvent(void *sender, void *param1);
    GenericEvent(void *sender, void *param1, void *param2);
    ~GenericEvent() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;

    long long GetEventID();
    void SetStatusFlag(EventStatusFlags_t flag, bool set);
    bool GetStatusFlag(EventStatusFlags_t flag);
    void SetNextEvent(GenericEvent *next);
    GenericEvent *GetNextEvent();
};

class EventDispatcher
{
public:
    GenericEvent *m_pEvents;        // 0x08: readable this frame
    GenericEvent *m_pNewEvents;     // 0x10: broadcast this frame
    GenericEvent *m_pLastNewEvent;  // 0x18
    bool m_bDeleting;               // 0x20

    static Reflection::ClassDesc *CD;

    EventDispatcher();
    virtual Reflection::ClassDesc *GetCD();
    virtual bool IsKindOf(char *name);
    virtual bool IsKindOf(Reflection::ClassDesc *desc);
    virtual ~EventDispatcher();
    static void *InstantiateClass();

    void BroadcastEvent(GenericEvent *event);
    int Update();
    void SwapLists();
    void DeleteList(GenericEvent *first);
    long long GetEventsCount();
    GenericEvent *GetFirstEvent(Reflection::ClassDesc *kind);
    GenericEvent *GetNextEvent(GenericEvent *after, Reflection::ClassDesc *kind);
    GenericEvent *GetEvent(Reflection::ClassDesc *kind, void *sender);
    void RemoveFromSender(void *sender);
};

} } }
