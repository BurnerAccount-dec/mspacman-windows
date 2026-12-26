// NamcoWorks::System::Instruments::Profiler, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/System/Instruments/Profiler.h"
#include "NamcoWorksApi/Time/HighResTimer.h"
#include "Platform/Log.h"
#include <cstring>

namespace NamcoWorks { namespace System { namespace Instruments {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Time::HighResTimer;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;

Profiler *Profiler::m_pKernelModuleInst;
ClassDesc *Profiler::CD;

// 0x368358
Profiler::Profiler()
{
    m_pKernelModuleInst = this;
    m_iLastClock = HighResTimer::GetClockValue(false);
    m_iSecondTime = 0;
    m_iSecondFrames = 0;
    m_iTriangles = 0;
    m_fFramesPerSecond = 0.0f;
    m_iDrawPrimitives = 0;
    m_iTimeSinceResults = 0;
    m_iResultsInterval = 10000;
}

// prints the results once more
Profiler::~Profiler()
{
    PresentResults();
    DeleteAll();
    m_pKernelModuleInst = nullptr;
}

// 0x368434
void *Profiler::InstantiateClass()
{
    return new Profiler();
}

// 0x2b1ff8
ClassDesc *Profiler::GetCD()
{
    return CD;
}

// 0x360c70
bool Profiler::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358f40
bool Profiler::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32a1d8
String Profiler::GetDescription()
{
    return String("Profiler");
}

// 0x2b8498
int Profiler::Start()
{
    return 0;
}

// 0x2b84a0
int Profiler::Stop()
{
    return 0;
}

// Frames per second each second (frames scaled by the time the second took); last frame's triangle and draw counts;
// the results every m_iResultsInterval ms of kernel time. The module's widgets are not ticked.
// 0x326b68
int Profiler::OnTick(long long ticks)
{
    m_iSecondFrames = m_iSecondFrames + 1;
    long long now = HighResTimer::GetClockValue(false);
    long long last = m_iLastClock;
    m_iLastClock = now;
    long long elapsed = (now - last) + m_iSecondTime;
    m_iSecondTime = elapsed;
    if (1000 < elapsed) {
        long long frames = m_iSecondFrames;
        m_iSecondFrames = 0;
        m_iSecondTime = elapsed - 1000;
        m_fFramesPerSecond = (float)frames * ((float)elapsed / 1000.0f);
    }
    m_iLastTriangles = m_iTriangles;
    m_iLastDrawPrimitives = m_iDrawPrimitives;
    long long total = m_iTimeSinceResults;
    m_iTriangles = 0;
    m_iDrawPrimitives = 0;
    m_iTimeSinceResults = ticks + total;
    if (m_iResultsInterval <= ticks + total) {
        PresentResults();
        m_iTimeSinceResults = 0;
    }
    return 0;
}

// returns its index; the caller copies the current call stack into it
// 0x368680
int Profiler::AddProfilingPoint(const char *name)
{
    profiling_point_t *point = new profiling_point_t();
    point->m_sName = name;
    point->m_iCalls = 0;
    point->m_dLastTime = 0.0;
    point->m_dTotalTime = 0.0;
    m_Points.Add(point);
    return m_Points.m_nCount - 1;
}

// 0x317a20
Profiler::profiling_point_t *Profiler::GetProfilingPoint(const char *name)
{
    for (long i = 0; (int)i < m_Points.m_nCount; i++) {
        if (m_Points[(int)i]->m_sName.Equals(name))
            return m_Points[(int)i];
    }
    return nullptr;
}

// whether the points being timed now are the ones the point was added under
// 0x2fdf68
bool Profiler::CompareCallStacks(profiling_point_t *point)
{
    if (m_CallStack.m_nCount == point->m_CallStack.m_nCount) {
        for (long i = 0; (int)i < m_CallStack.m_nCount; i++) {
            if (m_CallStack[(int)i] != point->m_CallStack[(int)i])
                return false;
        }
        return true;
    }
    return false;
}

// "   path>name: total ms/percent of the first point in its stack/calls"
// 0x3269c0
void Profiler::PresentResults()
{
    if (m_Points.m_nCount == 0)
        return;
    for (long i = 0; (int)i < m_Points.m_nCount; i++) {
        profiling_point_t *point = m_Points[(int)i];
        char path[512];
        path[0] = '\0';
        for (long j = 0; (int)j < point->m_CallStack.m_nCount; j++) {
            String part;
            part.Printf("%s>%s", path, point->m_CallStack[(int)j]->m_sName.c_str());
            strcpy(path, part.c_str());
        }
        double percent = 100.0;
        if (point->m_CallStack.m_nCount != 0)
            percent = (point->m_dTotalTime * 100.0) / point->m_CallStack[0]->m_dTotalTime;
        _nwKrnOutPrintfI("   %s>%s: %.2fms/%.1f%%/%d calls\n", path, point->m_sName.c_str(), point->m_dTotalTime, percent,
                         (int)point->m_iCalls);
    }
    _nwKrnOutPrintfI("-----------------------------------------------------------------------\n");
    _nwKrnOutPrintfI("\n");
    _nwKrnOutPrintfI("\n");
    _nwKrnOutPrintfI("\n");
}

// 0x2ff084
void Profiler::PresentResultsTime(const int &milliseconds)
{
    m_iResultsInterval = (long long)milliseconds;
}

// 0x368478
void Profiler::DeleteAll()
{
    for (long i = 0; (int)i < m_Points.m_nCount; i++) {
        profiling_point_t *point = m_Points[(int)i];
        if (point != nullptr) {
            delete point;
            m_Points[(int)i] = nullptr;
        }
    }
}

// 0x2fdfbc
float Profiler::GetFramesPerSecondMedian()
{
    return m_fFramesPerSecond;
}

// 0x2fdfc4
void Profiler::IncreaseTriangleCount(long long count)
{
    m_iTriangles = m_iTriangles + count;
}

// 0x2fdfd4
void Profiler::IncreaseDrawPrimitiveCount(long long count)
{
    m_iDrawPrimitives = m_iDrawPrimitives + count;
}

// 0x2ff054
long long Profiler::GetTriangleCount()
{
    return m_iLastTriangles;
}

// 0x2ff05c
long long Profiler::GetDrawPrimitiveCount()
{
    return m_iLastDrawPrimitives;
}

// 0x2ff064
float Profiler::GetMTrianglesPerSecound()
{
    return ((float)m_iLastTriangles * m_fFramesPerSecond) / 1e+06f;
}

} } }
