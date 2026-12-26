// NamcoWorks::System::Kernel daemons, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/Grin/Widget.h"

namespace NamcoWorks { namespace System { namespace Kernel {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;

ClassDesc *KernelDaemon::CD;
ClassDesc *KernelModule::CD;
ClassDesc *KernelProcess::CD;
ClassDesc *KernelSignal::CD;

// ---------------------------------------------------------------- KernelDaemon

// 0x35d174
KernelDaemon::KernelDaemon()
{
    m_bPaused = false;
}

KernelDaemon::~KernelDaemon()
{
}

// 0x2b1fa8
ClassDesc *KernelDaemon::GetCD()
{
    return CD;
}

// 0x360c34
bool KernelDaemon::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359570
bool KernelDaemon::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32a208
String KernelDaemon::GetDescription()
{
    return String("Kernel Daemon");
}

// ticks the daemon's widgets, then looks for signal 3 (the answer is not used)
// 0x2fff94
int KernelDaemon::OnTick(long long ticks)
{
    for (long i = 0; (int)i < m_UserInterface.m_nCount; i++) {
        Grin::Widget *widget = (Grin::Widget *)m_UserInterface[(int)i];
        widget->Update(ticks);
    }
    int signal = 3;
    ReceivedKernelSignal(signal);
    return 0;
}

// 0x2b84a8
void KernelDaemon::DaemonPause()
{
    m_bPaused = true;
}

// 0x2b84b4
void KernelDaemon::DaemonResume()
{
    m_bPaused = false;
}

// 0x2b84bc
bool KernelDaemon::DaemonIsPaused()
{
    return m_bPaused;
}

// a command from the program arguments ("Name:command"): "activate" activates the daemon's widgets, anything else
// hides them
// 0x317734
bool KernelDaemon::DaemonRunCommand(const String &command)
{
    for (long i = 0; (int)i < m_UserInterface.m_nCount; i++) {
        Grin::Widget *widget = (Grin::Widget *)m_UserInterface[(int)i];
        if (command.Equals("activate"))
            widget->Activate();
        else
            widget->Hide();
    }
    return true;
}

// whether that signal is among this frame's events
// 0x2fff28
bool KernelDaemon::ReceivedKernelSignal(const int &signal)
{
    Events::GenericEvent *event = Root::Events()->GetFirstEvent(KernelSignal::CD);
    while (true) {
        if (event == nullptr)
            return false;
        if (((KernelSignal *)event)->m_iSignal == signal)
            break;
        event = Root::Events()->GetNextEvent(event, KernelSignal::CD);
    }
    return true;
}

// 0x365c90
void KernelDaemon::RegisterUserInterfaceElement(void *widget)
{
    void *added = widget;
    m_UserInterface.Add(added);
}

// 0x365aa8
void KernelDaemon::UnregisterUserInterfaceElement(void *widget)
{
    m_UserInterface.Remove(widget);
}

// copies the list (the vector is copied over, then the count)
// 0x300020
void KernelDaemon::GetUserInterfaceElements(Array<void *> &widgets)
{
    if (&widgets != &m_UserInterface)
        widgets.m_Items = m_UserInterface.m_Items;
    widgets.m_nCount = m_UserInterface.m_nCount;
}

// ---------------------------------------------------------------- KernelModule

// 0x35d1c4
KernelModule::KernelModule()
{
}

KernelModule::~KernelModule()
{
}

// 0x35d1f0
void *KernelModule::InstantiateClass()
{
    return new KernelModule();
}

// 0x2b1fb8
ClassDesc *KernelModule::GetCD()
{
    return CD;
}

// 0x360bf8
bool KernelModule::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359528
bool KernelModule::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32a238
String KernelModule::GetDescription()
{
    return String("Kernel Module");
}

// 0x2b84c4
int KernelModule::Start()
{
    return 0;
}

// 0x2b84cc
int KernelModule::Stop()
{
    return 0;
}

// 0x300004
int KernelModule::OnTick(long long ticks)
{
    KernelDaemon::OnTick(ticks);
    return 0;
}

// ---------------------------------------------------------------- KernelProcess

// 0x35d6e0
KernelProcess::KernelProcess()
{
}

KernelProcess::~KernelProcess()
{
}

// 0x2b1fc8
ClassDesc *KernelProcess::GetCD()
{
    return CD;
}

// 0x360bbc
bool KernelProcess::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358e20
bool KernelProcess::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// the tray button shows or hides the process's first widget, and activates it when it is shown
// 0x2bc22c
void KernelProcess::OnTrayButtonPressed()
{
    if (0 < m_UserInterface.m_nCount) {
        Grin::Widget *widget = (Grin::Widget *)m_UserInterface[0];
        widget->Show(!widget->IsVisible());
        if (widget->IsVisible())
            widget->Activate();
    }
}

// 0x2b84d4
int KernelProcess::OnRotate()
{
    return 0;
}

// ---------------------------------------------------------------- KernelSignal

// 0x35a8d0
KernelSignal::KernelSignal()
{
    m_iSignal = 0;
}

KernelSignal::KernelSignal(int signal) : Events::GenericEvent(nullptr, nullptr)
{
    m_iSignal = signal;
}

KernelSignal::~KernelSignal()
{
}

// 0x35a900
void *KernelSignal::InstantiateClass()
{
    return new KernelSignal();
}

// 0x2b1fe8
ClassDesc *KernelSignal::GetCD()
{
    return CD;
}

// 0x357b90
bool KernelSignal::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357b48
bool KernelSignal::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

} } }
