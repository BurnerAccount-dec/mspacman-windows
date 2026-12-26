// NamcoWorks::System::Kernel::Root, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Instruments/Profiler.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorksApi/Time/HighResTimer.h"
#include "NamcoWorksApi/Split.h"
#include "Platform/Log.h"
#include <chrono>
#include <thread>

namespace NamcoWorks { namespace System { namespace Kernel {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Time::HighResTimer;
using Instruments::Profiler;
using Reflection::ClassLibrary;

long long Root::m_iTickInterval;
long long Root::m_iFrameID;
String Root::m_sLastRendererName;
bool Root::m_bAdvanceOneFrame;
bool Root::m_bFreezeOneFrame;
bool Root::m_bRunCommands;
Array<int> Root::m_pProcessesToBeKilled;
Array<Reflection::nw_property *> Root::m_pDelayedInvalidates;
int Root::m_iCurrentTimeframeProcess;
Events::EventDispatcher *Root::m_pEventDispatcher;
Reflection::nwObject *Root::m_pUserInterface;
bool Root::m_bKernelResumed;
bool Root::m_bKernelPaused;
bool Root::m_bNeedToShutdown;
bool Root::m_bKernelForeground;
bool Root::m_bKernelSuspended;
long long Root::m_iLastTick;
long long Root::m_iStartTime;
Array<KernelProcess *> Root::m_pRunningProcesses;
Array<KernelModule *> Root::m_pRunningModules;
Array<Array<void (*)()>> Root::m_pEventsObserversArray;

// 0x5bd298 and 0x5bd2a0: the profiling points of a frame's paint and update, made the first time a profiler is there
static Profiler::profiling_point_t *s_pPaintPoint;
static Profiler::profiling_point_t *s_pUpdatePoint;

// 0x2ff20c
Root::Root()
{
}

// 0x42cfe8
Root::~Root()
{
    Shutdown(true);
}

// Three observer lists; the clock starts; the event dispatcher is made
// 0x42c274
void Root::Start()
{
    m_pEventsObserversArray.Resize(3);
    for (long i = 0; i < 3; i++) {
        Array<void (*)()> copy(m_pEventsObserversArray[(int)i]);
        copy.Resize(0);
    }
    m_bKernelForeground = true;
    m_iLastTick = TimeCurrent();
    m_iStartTime = TimeCurrent();
    m_bKernelSuspended = false;
    m_bKernelPaused = false;
    m_bKernelResumed = false;
    m_iFrameID = 0;
    m_iCurrentTimeframeProcess = 0;
    m_pEventDispatcher = new Events::EventDispatcher();
}

// Now: signal 3, every process and module stopped and deleted, then the dispatcher, the user interface and the
// class library. The observer lists are dropped one at a time. Otherwise it only asks for a shutdown.
// 0x42c53c
void Root::Shutdown(bool now)
{
    if (!now) {
        m_bNeedToShutdown = true;
        return;
    }
    SendSignal(3);
    KillProcesses();
    StopModules();
    if (m_pEventDispatcher != nullptr) {
        delete m_pEventDispatcher;
        m_pEventDispatcher = nullptr;
    }
    if (m_pUserInterface != nullptr)
        delete m_pUserInterface;
    ClassLibrary *library = ClassLibrary::m_pInstance;
    m_pUserInterface = nullptr;
    if (ClassLibrary::m_pInstance != nullptr)
        delete library;
    for (int round = 3; round != 0; round--) {
        Array<void (*)()> first(m_pEventsObserversArray[0]);
        for (int i = 0; i < first.m_nCount; i++) {
            if (0 < first.m_nCount)
                first.Resize((unsigned int)(first.m_nCount - 1));
        }
        if (0 < m_pEventsObserversArray.m_nCount) {
            for (int i = 1; i < m_pEventsObserversArray.m_nCount; i++) {
                m_pEventsObserversArray[i - 1].m_Items = m_pEventsObserversArray[i].m_Items;
                m_pEventsObserversArray[i - 1].m_nCount = m_pEventsObserversArray[i].m_nCount;
            }
            m_pEventsObserversArray.Resize((unsigned int)(m_pEventsObserversArray.m_nCount - 1));
        }
    }
}

// One kernel frame, when at least m_iTickInterval ms have passed (a clock that went backwards just restarts the wait).
// A frozen frame passes -1 and does not update; advancing one frame passes 16 ms. The user interface is painted
// before the update, with the renderer's BeginFrame before it and EndFrame after the update.
// 0x36872c
void Root::Tick()
{
    long long now = TimeCurrent();
    long long ticks = now - m_iLastTick;
    if (ticks < m_iTickInterval) {
        if (-1 < ticks)
            return;
        m_iLastTick = now;
        return;
    }
    m_iFrameID = m_iFrameID + 1;
    if (m_bFreezeOneFrame)
        ticks = -1;
    if (m_bAdvanceOneFrame)
        ticks = 0x10;
    m_iLastTick = now;
    if (!m_bKernelPaused) {
        if (m_bKernelResumed) {
            m_bKernelResumed = false;
            m_bKernelSuspended = false;
            SendSignal(2);
            _nwKrnOutPrintfI("kernel: resumed.\n");
            m_bFreezeOneFrame = false;
            m_bAdvanceOneFrame = false;
        }
    } else {
        SendSignal(1);
        _nwKrnOutPrintfI("kernel: suspended.\n");
    }
    if (!m_bKernelSuspended) {
        HighResTimer timer;
        if (m_pUserInterface != nullptr) {
            Profiler *profiler = Profiler::m_pKernelModuleInst;
            if (s_pPaintPoint == nullptr && profiler != nullptr) {
                int index = profiler->AddProfilingPoint("NAMCOW_SYS_PAINT");
                s_pPaintPoint = profiler->m_Points[index];
                s_pPaintPoint->m_CallStack.m_Items = profiler->m_CallStack.m_Items;
                s_pPaintPoint->m_CallStack.m_nCount = profiler->m_CallStack.m_nCount;
            }
            profiler = Profiler::m_pKernelModuleInst;
            bool timing;
            if (profiler == nullptr || !profiler->CompareCallStacks(s_pPaintPoint)) {
                timing = false;
            } else {
                timing = true;
                timer.TimeMark();
                profiler->m_CallStack.Add(s_pPaintPoint);
            }
            Rendering::Renderer *renderer = Rendering::Renderer::m_pKernelModuleInst;
            if (renderer != nullptr) {
                renderer->BeginFrame();
                ((Grin::Widget *)m_pUserInterface)->Paint(renderer, nullptr);
            }
            profiler = Profiler::m_pKernelModuleInst;
            if (timing && profiler != nullptr) {
                s_pPaintPoint->m_iCalls = s_pPaintPoint->m_iCalls + 1;
                s_pPaintPoint->m_dLastTime = timer.TimeFromMark();
                s_pPaintPoint->m_dTotalTime = s_pPaintPoint->m_dTotalTime + s_pPaintPoint->m_dLastTime;
                profiler->m_CallStack.Pop();
            }
        }
        Profiler *profiler = Profiler::m_pKernelModuleInst;
        if (s_pUpdatePoint == nullptr && profiler != nullptr) {
            int index = profiler->AddProfilingPoint("NAMCOW_SYS_UPDATE");
            s_pUpdatePoint = profiler->m_Points[index];
            s_pUpdatePoint->m_CallStack.m_Items = profiler->m_CallStack.m_Items;
            s_pUpdatePoint->m_CallStack.m_nCount = profiler->m_CallStack.m_nCount;
        }
        profiler = Profiler::m_pKernelModuleInst;
        if (profiler == nullptr || !profiler->CompareCallStacks(s_pUpdatePoint)) {
            if (ticks != -1)
                DoTick(ticks);
        } else {
            timer.TimeMark();
            profiler->m_CallStack.Add(s_pUpdatePoint);
            if (ticks != -1)
                DoTick(ticks);
            profiler = Profiler::m_pKernelModuleInst;
            if (profiler != nullptr) {
                s_pUpdatePoint->m_iCalls = s_pUpdatePoint->m_iCalls + 1;
                s_pUpdatePoint->m_dLastTime = timer.TimeFromMark();
                s_pUpdatePoint->m_dTotalTime = s_pUpdatePoint->m_dTotalTime + s_pUpdatePoint->m_dLastTime;
                profiler->m_CallStack.Pop();
            }
        }
        if (m_pUserInterface != nullptr && Rendering::Renderer::m_pKernelModuleInst != nullptr)
            Rendering::Renderer::m_pKernelModuleInst->EndFrame();
    }
    if (!m_bRunCommands) {
        ProcessRunArguments();
        m_bRunCommands = true;
    }
    while (m_pProcessesToBeKilled.m_nCount != 0) {
        int index = m_pProcessesToBeKilled[m_pProcessesToBeKilled.m_nCount - 1];
        m_pProcessesToBeKilled.Pop();
        KillProcess(index, true);
    }
    if (m_bKernelPaused) {
        m_bKernelPaused = false;
        m_bKernelSuspended = true;
    }
}

// The events of the frame before become readable; the user interface, the modules and the processes are ticked
// (paused ones skipped); the invalidations held back during the frame are run.
// 0x338a74
void Root::DoTick(long long ticks)
{
    if (m_pEventDispatcher != nullptr)
        m_pEventDispatcher->Update();
    m_iCurrentTimeframeProcess = 0;
    if (m_pUserInterface != nullptr)
        ((Grin::Widget *)m_pUserInterface)->Update(ticks);
    for (long i = 0; (int)i < m_pRunningModules.m_nCount; i++) {
        KernelModule *module = m_pRunningModules[(int)i];
        if (!module->DaemonIsPaused())
            module->OnTick(ticks);
    }
    for (long i = 0; (int)i < m_pRunningProcesses.m_nCount; i++) {
        m_iCurrentTimeframeProcess = (int)i + 1;
        KernelProcess *process = m_pRunningProcesses[(int)i];
        if (process != nullptr && !process->DaemonIsPaused())
            process->OnTick(ticks);
    }
    m_iCurrentTimeframeProcess = 0;
    for (long i = 0; (int)i < m_pDelayedInvalidates.m_nCount; i++)
        m_pDelayedInvalidates[(int)i]->Invalidate();
    m_pDelayedInvalidates.Clear();
    m_iCurrentTimeframeProcess = 0;
}

// suspended from the next frame
// 0x36a0d0
void Root::Suspend()
{
    if (!m_bKernelSuspended) {
        _nwKrnOutPrintfI("kernel: suspend().\n");
        m_bKernelPaused = true;
        CallObservers(OBSERVERS_SUSPEND);
    }
}

// 0x36a22c
void Root::Resume()
{
    if (!m_bKernelSuspended && !m_bKernelPaused)
        return;
    _nwKrnOutPrintfI("kernel: resume().\n");
    m_bKernelResumed = true;
    CallObservers(OBSERVERS_RESUME);
}

// 0x2ff2f8
void Root::SuspendOneFrame()
{
    m_bFreezeOneFrame = true;
    m_bAdvanceOneFrame = false;
}

// 0x2ff318
void Root::ResumeOneFrame()
{
    m_bFreezeOneFrame = false;
    m_bAdvanceOneFrame = true;
}

// 0x2ff210
bool Root::IsKernelSuspended()
{
    return m_bKernelSuspended;
}

// 0x36a294
void Root::SetForeground(bool foreground)
{
    if (m_bKernelForeground != foreground) {
        m_bKernelForeground = foreground;
        const char *message;
        if (foreground) {
            CallObservers(OBSERVERS_RESUME);
            message = "kernel: going to foreground ...\n";
        } else {
            CallObservers(OBSERVERS_SUSPEND);
            message = "kernel: going to background ...\n";
        }
        _nwKrnOutPrintfI(message);
    }
}

// 0x2ff6e4
bool Root::IsForeground()
{
    return m_bKernelForeground;
}

// 0x2ff74c
long long Root::GetKernelFrameID()
{
    return m_iFrameID;
}

// 0x2ffec4
void Root::SetTickInterval(long long milliseconds)
{
    m_iTickInterval = milliseconds;
}

// 0x2ffed4
long long Root::GetTickInterval()
{
    return m_iTickInterval;
}

// milliseconds
// 0x2ff424
long long Root::TimeCurrent()
{
    return HighResTimer::GetClockValue(false);
}

// 0x2ff510
long long Root::TimeFromStart()
{
    return TimeCurrent() - m_iStartTime;
}

// usleep in the game
// 0x2ff2ec
int Root::SleepThread(long long milliseconds)
{
    std::this_thread::sleep_for(std::chrono::microseconds((long long)((int)milliseconds * 1000)));
    return 0;
}

// empty in the game
// 0x2ff538
void Root::WaitForProcessedEvents()
{
}

// returns the width it is given
// 0x2ff2e8
int Root::InitRenderer(int width, int)
{
    return width;
}

// the class name of the first running module that is a renderer, or "null"
// 0x35ff78
String Root::GetRendererModuleName()
{
    for (long i = 0; (int)i < m_pRunningModules.m_nCount; i++) {
        if (ClassLibrary::Instance()->IsKindOf(m_pRunningModules[(int)i]->GetCD(), Rendering::Renderer::CD))
            return String(m_pRunningModules[(int)i]->GetCD()->m_sName);
    }
    return String("null");
}

// 0x36a128: restarts the renderer module (when there is one) after its context was lost, then tells the resources and
// the observers of list 2
void Root::RefreshRenderer()
{
    m_sLastRendererName = GetRendererModuleName();
    if (!m_sLastRendererName.Equals("null"))
        StopModule(m_sLastRendererName.c_str());
    if (!m_sLastRendererName.Equals("null")) {
        LoadModule(m_sLastRendererName.c_str());
        StartModule(m_sLastRendererName.c_str());
    }
    if (Resources::ResourceManager::m_pKernelModuleInst != nullptr)
        Resources::ResourceManager::m_pKernelModuleInst->OnRendererContextDestroy();
    CallObservers(2);
}

// ---------------------------------------------------------------- modules

// made by class name; it must be a KernelModule
// 0x369298
void Root::LoadModule(const char *name)
{
    int index = ModuleExists(name);
    if (index < 0) {
        KernelModule *module = (KernelModule *)ClassLibrary::Instance()->InvokeConstructor(name);
        if (module != nullptr) {
            if (module->IsKindOf(KernelModule::CD)) {
                m_pRunningModules.Add(module);
                return;
            }
            delete module;
        }
        _nwKrnOutPrintfI("kernel: could not load \"%s\".\n", name);
    } else {
        _nwKrnOutPrintfI("kernel: module \"%s\" is running already (%d).\n", name, index);
    }
}

// names separated by ';'
// 0x38350c
void Root::LoadModules(const char *names)
{
    String text(names);
    Array<String> list;
    NamcoWorksApi::Split(text, ";", list);
    for (long i = 0; (int)i < list.m_nCount; i++)
        LoadModule(list[(int)i].c_str());
}

// 0x2ff220
void Root::StartModules()
{
    m_iCurrentTimeframeProcess = 0;
    for (long i = 0; (int)i < m_pRunningModules.m_nCount; i++) {
        KernelModule *module = m_pRunningModules[(int)i];
        int result = module->Start();
        if (result < 0)
            _nwKrnOutPrintfI("kernel: module \"%s\" could not start (%d).\n", module->GetCD()->m_sName.c_str(), result);
        else
            _nwKrnOutPrintfI("kernel: module \"%s\" running.\n", module->GetCD()->m_sName.c_str());
    }
}

// 0x317b04
void Root::StartModule(const char *name)
{
    int index = ModuleExists(name);
    if (-1 < index)
        m_pRunningModules[index]->Start();
}

// stopped, taken off the list, deleted
// 0x369494
void Root::StopModule(const char *name)
{
    int index = ModuleExists(name);
    if (-1 < index) {
        KernelModule *module = m_pRunningModules[index];
        module->Stop();
        m_pRunningModules.RemoveAt(index, 1);
        delete module;
    }
}

// last loaded first
// 0x3695a4
void Root::StopModules()
{
    while (m_pRunningModules.m_nCount != 0)
        StopModule(m_pRunningModules[m_pRunningModules.m_nCount - 1]->GetCD()->m_sName.c_str());
    m_pRunningModules.Clear();
}

// 0x369584
void Root::RestartModule(const char *name)
{
    StopModule(name);
    LoadModule(name);
}

// by class name
// 0x317a8c
int Root::ModuleExists(const char *name)
{
    for (long i = 0; (int)i < m_pRunningModules.m_nCount; i++) {
        if (m_pRunningModules[(int)i]->GetCD()->m_sName.Equals(name))
            return (int)i;
    }
    return -1;
}

// ---------------------------------------------------------------- processes

// Made by class name (it must be a KernelProcess) or found running; started when asked. Returns its index, -1 when
// it could not be made.
// 0x3699e0
int Root::LoadProcess(const char *name, bool start)
{
    m_iCurrentTimeframeProcess = m_pRunningProcesses.m_nCount + 1;
    int index = ProcessExists(name);
    KernelProcess *process = nullptr;
    if (index < 0) {
        process = (KernelProcess *)ClassLibrary::Instance()->InvokeConstructor(name);
        if (process == nullptr || !process->IsKindOf(KernelProcess::CD)) {
            _nwKrnOutPrintfI("kernel: could not load \"%s\".\n", name);
            if (process != nullptr)
                delete process;
            return -1;
        }
        index = m_pRunningProcesses.m_nCount;
        m_pRunningProcesses.Add(process);
    } else {
        _nwKrnOutPrintfI("kernel: process \"%s\" is running already (%d).\n", name, index);
        process = m_pRunningProcesses[index];
    }
    if (start) {
        m_iCurrentTimeframeProcess = index + 1;
        int result = process->Start();
        if (result < 0)
            _nwKrnOutPrintfI("kernel: process \"%s\" could not start (%d).\n", process->GetCD()->m_sName.c_str(), result);
        else
            _nwKrnOutPrintfI("kernel: process \"%s\" running.\n", process->GetCD()->m_sName.c_str());
    }
    return index;
}

// 0x2ff338
void Root::StartProcesses()
{
    for (long i = 0; (int)i < m_pRunningProcesses.m_nCount; i++) {
        m_iCurrentTimeframeProcess = (int)i + 1;
        KernelProcess *process = m_pRunningProcesses[(int)i];
        int result = process->Start();
        if (result < 0)
            _nwKrnOutPrintfI("kernel: process \"%s\" could not start (%d).\n", process->GetCD()->m_sName.c_str(), result);
        else
            _nwKrnOutPrintfI("kernel: process \"%s\" running.\n", process->GetCD()->m_sName.c_str());
    }
}

// Now: stopped, its slot emptied (the list keeps its length), deleted. Otherwise at the end of the frame.
void Root::KillProcess(int index, bool now)
{
    int at = index;
    if (now) {
        KernelProcess *process = m_pRunningProcesses[at];
        int code = process->Stop();
        m_pRunningProcesses[at] = nullptr;
        _nwKrnOutPrintfI("kernel: process \"%s\" exited with code %d.\n", process->GetCD()->m_sName.c_str(), code);
        delete process;
    } else {
        m_pProcessesToBeKilled.Add(at);
    }
}

void Root::KillProcess(const char *name, bool now)
{
    int index = ProcessExists(name);
    if (-1 < index)
        KillProcess(index, now);
}

// every slot, emptied ones included, as in the game
// 0x369998
void Root::KillProcesses()
{
    for (int i = 0; i < m_pRunningProcesses.m_nCount; i++)
        KillProcess(i, true);
    m_pRunningProcesses.Clear();
}

// 0x369b9c
void Root::RestartProcess(const char *name)
{
    KillProcess(name, true);
    LoadProcess(name, false);
}

// by class name, skipping emptied slots
// 0x3176c0
int Root::ProcessExists(const char *name)
{
    for (long i = 0; (int)i < m_pRunningProcesses.m_nCount; i++) {
        KernelProcess *process = m_pRunningProcesses[(int)i];
        if (process != nullptr && process->GetCD()->m_sName.Equals(name))
            return (int)i;
    }
    return -1;
}

// 1 + its index, -1 when it is not running
// 0x2ffee4
int Root::GetProcessID(void *process)
{
    for (long i = 0; (int)i < m_pRunningProcesses.m_nCount; i++) {
        if (m_pRunningProcesses[(int)i] == process)
            return (int)i + 1;
    }
    return -1;
}

// ID 0 (no process) always counts as running; an emptied slot does not; a paused process does not
// 0x2ff684
bool Root::IsProcessRunning(long long id)
{
    if (id == 0)
        return true;
    KernelProcess *process = m_pRunningProcesses[(int)id - 1];
    if (process == nullptr)
        return false;
    return !process->DaemonIsPaused();
}

// 0x2ff53c
int Root::GetCurrentTimesliceProcess()
{
    return m_iCurrentTimeframeProcess;
}

// 0x2ff678
Array<KernelProcess *> *Root::GetRunningProcesses()
{
    return &m_pRunningProcesses;
}

// a module or, failing that, a process, by class name
// 0x317b3c
KernelDaemon *Root::GetRunningDaemon(const char *name)
{
    int index = ModuleExists(name);
    if (index < 0) {
        index = ProcessExists(name);
        if (index < 0)
            return nullptr;
        return m_pRunningProcesses[index];
    }
    return m_pRunningModules[index];
}

// ---------------------------------------------------------------- the rest

// runs the program arguments again on the next frame
// 0x2ff6d4
void Root::RunProgramArgs()
{
    m_bRunCommands = false;
}

// Each argument after the first of the form "Daemon:command" goes to that daemon's DaemonRunCommand
// 0x332f44
void Root::ProcessRunArguments()
{
    Array<String> &arguments = Configuration::DeviceProfile::m_pProgramArgs;
    for (int i = 1; i < arguments.m_nCount; i++) {
        String argument(arguments[i]);
        int colon = argument.Find(':', 0);
        if (-1 < colon) {
            String name(argument);
            name[(unsigned int)colon] = '\0';
            KernelDaemon *daemon = GetRunningDaemon(name.c_str());
            if (daemon == nullptr) {
                _nwKrnOutPrintfI("kernel ARGS: daemon \"%s\" does not exist.\n", name.c_str());
            } else {
                name = argument;
                name.Delete(0, (unsigned int)(colon + 1));
                daemon->DaemonRunCommand(name);
            }
        }
    }
}

// the user interface, made by class name; it must be a widget, and is shown
// 0x36003c
void Root::EnableUserInterface(const char *name)
{
    m_iCurrentTimeframeProcess = 0;
    Reflection::nwObject *object = (Reflection::nwObject *)ClassLibrary::Instance()->InvokeConstructor(name);
    _nwKrnOutPrintfI("kernel: invoke constructor: \"%s\"\n", name);
    if (object == nullptr || !object->IsKindOf(Grin::Widget::CD)) {
        _nwKrnOutPrintfI("kernel: could not load user interface \"%s\".\n", name);
        if (object != nullptr)
            delete object;
    } else {
        ((Grin::Widget *)object)->Show(true);
        _nwKrnOutPrintfI("kernel: user interface \"%s\" started.\n", name);
        m_pUserInterface = object;
    }
}

// 0x2ffeb4
Events::EventDispatcher *Root::Events()
{
    return m_pEventDispatcher;
}

// 0x35ade4
void Root::PostSignal(int signal)
{
    if (Events() != nullptr)
        Events()->BroadcastEvent(new KernelSignal(signal));
}

// 0x35ae54
void Root::SendSignal(int signal)
{
    if (Events() != nullptr)
        Events()->BroadcastEvent(new KernelSignal(signal));
}

// once per property per frame
// 0x339da0
void Root::AddDelayedInvalidate(Reflection::nw_property *property)
{
    for (long i = 0; (int)i < m_pDelayedInvalidates.m_nCount; i++) {
        if (m_pDelayedInvalidates[(int)i] == property)
            return;
    }
    m_pDelayedInvalidates.Add(property);
}

// 0x36a2f8
void Root::AddObserver(void (*observer)(), int list)
{
    m_pEventsObserversArray[list].Add(observer);
}

// 0x369ec8
void Root::RemoveObserver(void (*observer)(), int list)
{
    m_pEventsObserversArray[list].Remove(observer);
}

// calls a copy of the list, so observers can change it
// 0x36a044
void Root::CallObservers(int list)
{
    if (m_pEventsObserversArray.m_nCount != 0) {
        Array<void (*)()> observers(m_pEventsObserversArray[list]);
        for (long i = 0; (int)i < observers.m_nCount; i++)
            observers[(int)i]();
    }
}

} } }
