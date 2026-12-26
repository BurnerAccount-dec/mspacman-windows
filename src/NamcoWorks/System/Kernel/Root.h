// NamcoWorks::System::Kernel::Root (libfmk.so, arm64): the engine's kernel. Every member is static.
// It loads modules and processes by class name, ticks them every frame (at most once per m_iTickInterval ms),
// paints the user interface through the renderer module, and keeps the event dispatcher.
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"

namespace NamcoWorks { namespace System { namespace Kernel {

class Root
{
public:
    // observer lists for CallObservers
    enum {
        OBSERVERS_RESUME = 0,       // resumed, or back in the foreground
        OBSERVERS_SUSPEND = 1,      // suspended, or sent to the background
        OBSERVERS_RENDERER = 2      // the renderer was restarted
    };

    static long long m_iTickInterval;               // 0x5bd6a0
    static long long m_iFrameID;                    // 0x5bd6a8
    static NamcoWorksApi::Types::String m_sLastRendererName;   // 0x5bd6b0
    static bool m_bAdvanceOneFrame;                 // 0x5bd6e0
    static bool m_bFreezeOneFrame;                  // 0x5bd6e1
    static bool m_bRunCommands;                     // 0x5bd6e2: the program arguments have been run
    static NamcoWorksApi::Types::Array<int> m_pProcessesToBeKilled;            // 0x5bd6e8
    static NamcoWorksApi::Types::Array<Reflection::nw_property *> m_pDelayedInvalidates;   // 0x5bd718
    static int m_iCurrentTimeframeProcess;          // 0x5bd748: 1 + the index of the process being ticked, 0 outside
    static Events::EventDispatcher *m_pEventDispatcher;    // 0x5bd750
    static Reflection::nwObject *m_pUserInterface;  // 0x5bd758: a Grin widget
    static bool m_bKernelResumed;                   // 0x5bd760
    static bool m_bKernelPaused;                    // 0x5bd761: suspended from the next frame
    static bool m_bNeedToShutdown;                  // 0x5bd762
    static bool m_bKernelForeground;                // 0x5bd763
    static bool m_bKernelSuspended;                 // 0x5bd764
    static long long m_iLastTick;                   // 0x5bd768
    static long long m_iStartTime;                  // 0x5bd770
    static NamcoWorksApi::Types::Array<KernelProcess *> m_pRunningProcesses;   // 0x5bd778
    static NamcoWorksApi::Types::Array<KernelModule *> m_pRunningModules;      // 0x5bd7a8
    static NamcoWorksApi::Types::Array<NamcoWorksApi::Types::Array<void (*)()>> m_pEventsObserversArray;  // 0x5bd7d8

    Root();
    ~Root();

    static void Start();
    static void Shutdown(bool now);
    static void Tick();
    static void DoTick(long long ticks);
    static void Suspend();
    static void Resume();
    static void SuspendOneFrame();
    static void ResumeOneFrame();
    static bool IsKernelSuspended();
    static void SetForeground(bool foreground);
    static bool IsForeground();
    static long long GetKernelFrameID();
    static void SetTickInterval(long long milliseconds);
    static long long GetTickInterval();
    static long long TimeCurrent();
    static long long TimeFromStart();
    static int SleepThread(long long milliseconds);
    static void WaitForProcessedEvents();
    static int InitRenderer(int width, int height);
    static NamcoWorksApi::Types::String GetRendererModuleName();
    static void RefreshRenderer();

    static void LoadModule(const char *name);
    static void LoadModules(const char *names);
    static void StartModules();
    static void StartModule(const char *name);
    static void StopModule(const char *name);
    static void StopModules();
    static void RestartModule(const char *name);
    static int ModuleExists(const char *name);

    static int LoadProcess(const char *name, bool start);
    static void StartProcesses();
    static void KillProcess(int index, bool now);
    static void KillProcess(const char *name, bool now);
    static void KillProcesses();
    static void RestartProcess(const char *name);
    static int ProcessExists(const char *name);
    static int GetProcessID(void *process);
    static bool IsProcessRunning(long long id);
    static int GetCurrentTimesliceProcess();
    static NamcoWorksApi::Types::Array<KernelProcess *> *GetRunningProcesses();
    static KernelDaemon *GetRunningDaemon(const char *name);

    static void RunProgramArgs();
    static void ProcessRunArguments();
    static void EnableUserInterface(const char *name);
    static Events::EventDispatcher *Events();
    static void PostSignal(int signal);
    static void SendSignal(int signal);
    static void AddDelayedInvalidate(Reflection::nw_property *property);
    static void AddObserver(void (*observer)(), int list);
    static void RemoveObserver(void (*observer)(), int list);
    static void CallObservers(int list);
};

} } }
