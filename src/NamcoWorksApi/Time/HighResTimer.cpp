// NamcoWorksApi::Time::HighResTimer, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
// The Android build read clock_gettime(CLOCK_MONOTONIC); here the same monotonic clock comes from std::chrono::steady_clock.
#include "NamcoWorksApi/Time/HighResTimer.h"
#include <chrono>
#include <ctime>

namespace NamcoWorksApi { namespace Time {

// 1000000 ticks a second (microseconds)
double HighResTimer::TicksPerSecond()
{
    return 1000000.0;
}

// Milliseconds, or with microseconds set microseconds worked out in single precision as the game does it
// (seconds * 1000000 and nanoseconds / 1000 each rounded to a float, added as floats, converted back unsigned)
long long HighResTimer::GetClockValue(bool microseconds)
{
    long long nanoseconds = (long long)std::chrono::duration_cast<std::chrono::nanoseconds>(
                                std::chrono::steady_clock::now().time_since_epoch()).count();
    long long seconds = nanoseconds / 1000000000;
    long long fraction = nanoseconds % 1000000000;
    if (microseconds)
        return (long long)(unsigned long long)((float)(seconds * 1000000) + (float)fraction / 1000.0f);
    return fraction / 1000000 + seconds * 1000;
}

long long HighResTimer::GetUnixTime()
{
    return (long long)time(nullptr);
}

void HighResTimer::TimeMark()
{
    m_iMark = GetClockValue(true);
}

// milliseconds since TimeMark
double HighResTimer::TimeFromMark()
{
    double ticks = TicksPerSecond();
    long long now = GetClockValue(true);
    return (double)(unsigned long long)(now - m_iMark) * (1000.0 / ticks);
}

} }
