// NamcoWorks::Grin::Standard::Timer (libfmk.so, arm64): a component that broadcasts a TimerEvent each time its interval
// has gone by, from the sender given, until paused. The desktop makes one of 400 ms for the text cursor's blink.
#pragma once
#include "NamcoWorks/Grin/GrinItem.h"
#include "NamcoWorks/System/Events/EventDispatcher.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

class TimerEvent : public System::Events::GenericEvent
{
public:
    static System::Reflection::ClassDesc *CD;

    TimerEvent();
    TimerEvent(void *sender, void *timer);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~TimerEvent() override;

    bool IsFrom(void *timer);
};

class Timer : public Component
{
public:
    long long m_nIdentifier;    // 0x158: -1 unless given
    long long m_nInterval;      // 0x160: milliseconds
    long long m_nElapsed;       // 0x168: since the last event
    void *m_pSender;            // 0x170: the events' sender
    bool m_bPaused;             // 0x178

    static System::Reflection::ClassDesc *CD;

    Timer();
    Timer(long long identifier, void *sender, long long interval);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Timer() override;
    NamcoWorksApi::Types::String GetDescription() override;
    int OnUpdate(long long ticks) override;

    long long GetIdentifier();
    long long GetInterval();
    void *GetSender();
    void SetInterval(long long interval);
    void Pause();
    void Resume(bool now);
};

} } }
