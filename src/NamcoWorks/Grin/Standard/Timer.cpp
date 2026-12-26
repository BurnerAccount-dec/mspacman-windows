// NamcoWorks::Grin::Standard::Timer, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Standard/Timer.h"
#include "NamcoWorks/System/Kernel/Root.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

using NamcoWorksApi::Types::String;
using System::Kernel::Root;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;

ClassDesc *TimerEvent::CD;
ClassDesc *Timer::CD;

// ---------------------------------------------------------------- TimerEvent

// 0x35a860
TimerEvent::TimerEvent()
{
}

// 0x35ac64: the timer is the first parameter
TimerEvent::TimerEvent(void *sender, void *timer) : GenericEvent(sender, timer)
{
}

// 0x35a88c
void *TimerEvent::InstantiateClass()
{
    return new TimerEvent();
}

// 0x2b35e0
ClassDesc *TimerEvent::GetCD()
{
    return CD;
}

// 0x357950
bool TimerEvent::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357908
bool TimerEvent::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35ec84
TimerEvent::~TimerEvent()
{
}

// 0x2deac8
bool TimerEvent::IsFrom(void *timer)
{
    return m_pParam1 == timer;
}

// ---------------------------------------------------------------- Timer

// 0x39e3d8
Timer::Timer()
{
    m_nInterval = 0;
    m_pSender = nullptr;
    m_nElapsed = 0;
    m_nIdentifier = -1;
    m_bPaused = false;
}

// 0x39e460
Timer::Timer(long long identifier, void *sender, long long interval)
{
    m_nIdentifier = identifier;
    m_pSender = sender;
    m_nInterval = interval;
    m_nElapsed = 0;
    m_bPaused = false;
}

// 0x39e41c
void *Timer::InstantiateClass()
{
    return new Timer();
}

// 0x2b35f0
ClassDesc *Timer::GetCD()
{
    return CD;
}

// 0x36299c
bool Timer::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3552d8
bool Timer::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x39e500
Timer::~Timer()
{
}

// 0x3284e4
String Timer::GetDescription()
{
    return String("System Timer");
}

// 0x35ac90: one event however many intervals went by; the rest is kept
int Timer::OnUpdate(long long ticks)
{
    if (!m_bPaused) {
        m_nElapsed += ticks;
        if (m_nInterval <= m_nElapsed) {
            m_nElapsed -= m_nInterval;
            if (Root::Events() != nullptr) {
                Root::Events()->BroadcastEvent(new TimerEvent(m_pSender, this));
            }
        }
    }
    return 1;
}

// 0x2dea9c
long long Timer::GetIdentifier()
{
    return m_nIdentifier;
}

// 0x2deaa4
long long Timer::GetInterval()
{
    return m_nInterval;
}

// 0x2deaac
void *Timer::GetSender()
{
    return m_pSender;
}

// 0x2deab4
void Timer::SetInterval(long long interval)
{
    m_nInterval = interval;
}

// 0x2deabc
void Timer::Pause()
{
    m_bPaused = true;
}

// 0x35ad28: now starts the interval again with an event at once
void Timer::Resume(bool now)
{
    if (now) {
        m_nElapsed = 0;
        if (Root::Events() != nullptr) {
            Root::Events()->BroadcastEvent(new TimerEvent(m_pSender, this));
        }
    }
    m_bPaused = false;
}

} } }
