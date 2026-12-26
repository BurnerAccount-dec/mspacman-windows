// NamcoWorksApi::Time::HighResTimer (libfmk.so, arm64)
#pragma once

namespace NamcoWorksApi { namespace Time {

class HighResTimer
{
public:
    long long m_iMark;   // 0x00

    static double TicksPerSecond();
    static long long GetClockValue(bool microseconds);
    static long long GetUnixTime();
    void TimeMark();
    double TimeFromMark();
};

} }
