// NamcoWorks::System::Kernel: KernelDaemon, KernelModule, KernelProcess and KernelSignal (libfmk.so, arm64).
// Modules are the engine's services (renderer, resources, threads, ...); processes are the running programs (the game).
// Both are daemons: the kernel ticks them every frame unless paused, and each ticks its user-interface widgets.
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorks/System/Events/EventDispatcher.h"

namespace NamcoWorks { namespace System { namespace Kernel {

class KernelDaemon : public Reflection::nwObject
{
public:
    bool m_bPaused;                                         // byte 0x0a of the object
    NamcoWorksApi::Types::Array<void *> m_UserInterface;    // 0x10: Grin widgets

    static Reflection::ClassDesc *CD;

    KernelDaemon();
    ~KernelDaemon() override;
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    virtual int Start() = 0;
    virtual int Stop() = 0;
    virtual int OnTick(long long ticks);
    virtual void DaemonPause();
    virtual void DaemonResume();
    virtual bool DaemonIsPaused();
    virtual bool DaemonRunCommand(const NamcoWorksApi::Types::String &command);

    bool ReceivedKernelSignal(const int &signal);
    void RegisterUserInterfaceElement(void *widget);
    void UnregisterUserInterfaceElement(void *widget);
    void GetUserInterfaceElements(NamcoWorksApi::Types::Array<void *> &widgets);
};

class KernelModule : public KernelDaemon
{
public:
    static Reflection::ClassDesc *CD;

    KernelModule();
    ~KernelModule() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    int Start() override;
    int Stop() override;
    int OnTick(long long ticks) override;
};

class KernelProcess : public KernelDaemon
{
public:
    static Reflection::ClassDesc *CD;

    KernelProcess();
    ~KernelProcess() override;
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    virtual void OnTrayButtonPressed();
    virtual int OnRotate();
};

// Signals the kernel broadcasts: 1 suspended, 2 resumed, 3 every daemon tick / shut down
class KernelSignal : public Events::GenericEvent
{
public:
    int m_iSignal;      // 0x3c

    static Reflection::ClassDesc *CD;

    KernelSignal();
    KernelSignal(int signal);
    ~KernelSignal() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
};

} } }
