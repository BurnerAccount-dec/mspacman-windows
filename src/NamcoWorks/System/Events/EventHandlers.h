// NamcoWorks::System::Events::EventHandlerClass and EventHandlers (libfmk.so, arm64): the callbacks an object
// calls when something happens to it, such as a Grin item being deleted. A handler is an object and up to four
// plain functions taking it; the list owns its handlers.
#pragma once
#include "NamcoWorksApi/Types/Array.h"

namespace NamcoWorks { namespace System { namespace Events {

class EventHandlerClass
{
public:
    void *m_pObject;                                    // 0x00: passed first to each function
    void (*m_pfnHandle)(void *object);                  // 0x08: called by DoHandle()
    void (*m_pfnHandle1)(void *object, void *param1);   // 0x10: called by DoHandle(param1)
    void (*m_pfnHandle2)(void *object, void *param1, void *param2); // 0x18: called by DoHandle(param1, param2)
    void *m_pfnOther;                                   // 0x20: only compared by Find(); nothing calls it

    void SetNull();
};

class EventHandlers
{
public:
    NamcoWorksApi::Types::Array<EventHandlerClass *> m_Handlers;   // 0x00

    EventHandlers();
    ~EventHandlers();

    int Find(EventHandlerClass *handler);
    EventHandlers &operator+=(EventHandlerClass *handler);
    EventHandlers &operator-=(EventHandlerClass *handler);
    bool DoHandle();
    bool DoHandle(void *param1);
    bool DoHandle(void *param1, void *param2);
};

} } }
