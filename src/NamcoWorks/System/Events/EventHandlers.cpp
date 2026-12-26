// NamcoWorks::System::Events::EventHandlers, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/System/Events/EventHandlers.h"

namespace NamcoWorks { namespace System { namespace Events {

// 0x2c1a68
void EventHandlerClass::SetNull()
{
    m_pObject = nullptr;
    m_pfnHandle = nullptr;
    m_pfnHandle1 = nullptr;
    m_pfnHandle2 = nullptr;
    m_pfnOther = nullptr;
}

// 0x33a380
EventHandlers::EventHandlers()
{
    m_Handlers.Clear();
}

// 0x33a334
EventHandlers::~EventHandlers()
{
    for (int i = 0; i < m_Handlers.m_nCount; i++) {
        if (m_Handlers[i] != nullptr) {
            delete m_Handlers[i];
        }
    }
}

// 0x2c1a80: the same object and the same first function that is set, of the four
int EventHandlers::Find(EventHandlerClass *handler)
{
    for (int i = 0; i < m_Handlers.m_nCount; i++) {
        EventHandlerClass *other = m_Handlers[i];
        if (other->m_pObject != handler->m_pObject) {
            continue;
        }
        bool same;
        if (other->m_pfnHandle != nullptr) {
            same = other->m_pfnHandle == handler->m_pfnHandle;
        } else if (other->m_pfnHandle1 != nullptr) {
            same = other->m_pfnHandle1 == handler->m_pfnHandle1;
        } else if (other->m_pfnHandle2 != nullptr) {
            same = other->m_pfnHandle2 == handler->m_pfnHandle2;
        } else if (other->m_pfnOther != nullptr) {
            same = other->m_pfnOther == handler->m_pfnOther;
        } else {
            continue;
        }
        if (same) {
            return i;
        }
    }
    return -1;
}

// 0x33a1ac: a handler already in the list is not added, and the one given is not deleted
EventHandlers &EventHandlers::operator+=(EventHandlerClass *handler)
{
    if (Find(handler) < 0) {
        m_Handlers.Add(handler);
    }
    return *this;
}

// 0x33a3d4: the handler in the list and the one given are both deleted
EventHandlers &EventHandlers::operator-=(EventHandlerClass *handler)
{
    int index = Find(handler);
    if (index >= 0) {
        if (m_Handlers[index] != nullptr) {
            delete m_Handlers[index];
        }
        m_Handlers.RemoveAt(index, 1);
    }
    if (handler != nullptr) {
        delete handler;
    }
    return *this;
}

// 0x2c1b10
bool EventHandlers::DoHandle()
{
    for (int i = 0; i < m_Handlers.m_nCount; i++) {
        EventHandlerClass *handler = m_Handlers[i];
        handler->m_pfnHandle(handler->m_pObject);
    }
    return m_Handlers.m_nCount > 0;
}

// 0x2c1c14
bool EventHandlers::DoHandle(void *param1)
{
    for (int i = 0; i < m_Handlers.m_nCount; i++) {
        EventHandlerClass *handler = m_Handlers[i];
        handler->m_pfnHandle1(handler->m_pObject, param1);
    }
    return m_Handlers.m_nCount > 0;
}

// 0x2c1c70
bool EventHandlers::DoHandle(void *param1, void *param2)
{
    for (int i = 0; i < m_Handlers.m_nCount; i++) {
        EventHandlerClass *handler = m_Handlers[i];
        handler->m_pfnHandle2(handler->m_pObject, param1, param2);
    }
    return m_Handlers.m_nCount > 0;
}

} } }
