// NamcoWorks::Modules::BrowserLaunch (libfmk.so, arm64): a kernel module that opens links in the device's browser
// (through the Java side) and passes the rate-me prompt on to the BrowserManager.
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"

namespace NamcoWorks { namespace Modules {

class BrowserLaunch : public System::Kernel::KernelModule
{
public:
    static BrowserLaunch *_instance;                // the first one made; cleared by any one deleted
    static BrowserLaunch *m_pKernelModuleInst;      // the last one made; never cleared
    static System::Reflection::ClassDesc *CD;

    BrowserLaunch();
    ~BrowserLaunch() override;
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    int Start() override;
    int Stop() override;

    static BrowserLaunch *GetInstance();
    void LaunchLink(const char *url);
    void LaunchRateMe();
    void LaunchMNG();
    void PromptRateMe();
    void SetRateMeTexts(const char *message, const char *title, const char *rateNow, const char *later, const char *never);
};

} }
