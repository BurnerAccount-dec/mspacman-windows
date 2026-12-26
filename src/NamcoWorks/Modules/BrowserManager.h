// NamcoWorks::Modules::BrowserManager (libfmk.so, arm64): a kernel module that keeps the rate-me prompt's texts and
// shows the prompt through the Java side.
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"

namespace NamcoWorks { namespace Modules {

class BrowserManager : public System::Kernel::KernelModule
{
public:
    // not set by the game's constructor (whatever operator new left): null here
    const char *m_szMessage;    // 0x40
    const char *m_szTitle;      // 0x48
    const char *m_szRateNow;    // 0x50
    const char *m_szLater;      // 0x58
    const char *m_szNever;      // 0x60

    static BrowserManager *_instance;               // the first one made; cleared by any one deleted
    static BrowserManager *m_pKernelModuleInst;     // the last one made; never cleared
    static System::Reflection::ClassDesc *CD;

    BrowserManager();
    ~BrowserManager() override;
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;

    static BrowserManager *GetInstance();
    void SetRateMeTexts(const char *message, const char *title, const char *rateNow, const char *later, const char *never);
    void PromptRateMe();
};

} }
