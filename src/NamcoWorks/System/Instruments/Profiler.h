// NamcoWorks::System::Instruments::Profiler (libfmk.so, arm64): a debug module that times named points (paint and
// update of each kernel frame, and any the game adds) and prints the results every 10 seconds; it also counts frames,
// triangles and draw calls. It is only there when it is loaded as a module.
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"

namespace NamcoWorks { namespace System { namespace Instruments {

class Profiler : public Kernel::KernelModule
{
public:
    struct profiling_point_t
    {
        NamcoWorksApi::Types::String m_sName;                           // 0x00
        double m_dTotalTime;                                            // 0x30: milliseconds
        double m_dLastTime;                                             // 0x38
        long long m_iCalls;                                             // 0x40
        NamcoWorksApi::Types::Array<profiling_point_t *> m_CallStack;   // 0x48: the points open when it was added
    };

    long long m_iTimeSinceResults;      // 0x40
    long long m_iResultsInterval;       // 0x48: 10000 ms
    long long m_iLastClock;             // 0x50
    long long m_iSecondTime;            // 0x58
    long long m_iSecondFrames;          // 0x60
    float m_fFramesPerSecond;           // 0x68
    long long m_iTriangles;             // 0x70: this frame
    long long m_iLastTriangles;         // 0x78: last frame
    long long m_iDrawPrimitives;        // 0x80
    long long m_iLastDrawPrimitives;    // 0x88
    NamcoWorksApi::Types::Array<profiling_point_t *> m_Points;      // 0x90
    NamcoWorksApi::Types::Array<profiling_point_t *> m_CallStack;   // 0xc0: the points being timed now

    static Profiler *m_pKernelModuleInst;
    static Reflection::ClassDesc *CD;

    Profiler();
    ~Profiler() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    int Start() override;
    int Stop() override;
    int OnTick(long long ticks) override;

    int AddProfilingPoint(const char *name);
    profiling_point_t *GetProfilingPoint(const char *name);
    bool CompareCallStacks(profiling_point_t *point);
    void PresentResults();
    void PresentResultsTime(const int &milliseconds);
    void DeleteAll();
    float GetFramesPerSecondMedian();
    void IncreaseTriangleCount(long long count);
    void IncreaseDrawPrimitiveCount(long long count);
    long long GetTriangleCount();
    long long GetDrawPrimitiveCount();
    float GetMTrianglesPerSecound();
};

} } }
