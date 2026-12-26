// NamcoWorks::Modules::BrowserLaunch, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Modules/BrowserLaunch.h"
#include "NamcoWorks/Modules/BrowserManager.h"
#include "Platform/JavaBridge.h"

namespace NamcoWorks { namespace Modules {

using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;

BrowserLaunch *BrowserLaunch::_instance;
BrowserLaunch *BrowserLaunch::m_pKernelModuleInst;
ClassDesc *BrowserLaunch::CD;

// 0x35d350
BrowserLaunch::BrowserLaunch()
{
    if (_instance == nullptr) {
        _instance = this;
    }
    m_pKernelModuleInst = this;
}

// 0x365008
BrowserLaunch::~BrowserLaunch()
{
    _instance = nullptr;
}

// 0x35d39c
void *BrowserLaunch::InstantiateClass()
{
    return new BrowserLaunch();
}

// 0x2b4020
ClassDesc *BrowserLaunch::GetCD()
{
    return CD;
}

// 0x361a50
bool BrowserLaunch::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3591c8
bool BrowserLaunch::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b8070
int BrowserLaunch::Start()
{
    return 1;
}

// 0x2b8068
int BrowserLaunch::Stop()
{
    return 1;
}

// 0x2ea5c0
BrowserLaunch *BrowserLaunch::GetInstance()
{
    return _instance;
}

// 0x2ea614
void BrowserLaunch::LaunchLink(const char *url)
{
    JavaCallback_Launch_Link(url);
}

// 0x2ea61c: the game's link (another game's store page)
void BrowserLaunch::LaunchRateMe()
{
    LaunchLink("market://search?q=pname:com.namco.madtracks");
}

// 0x2ea628
void BrowserLaunch::LaunchMNG()
{
    LaunchLink("market://search?q=pub:Namco Networks");
}

// 0x2ea634
void BrowserLaunch::PromptRateMe()
{
    BrowserManager::GetInstance()->PromptRateMe();
}

// 0x2ea64c
void BrowserLaunch::SetRateMeTexts(const char *message, const char *title, const char *rateNow, const char *later,
                                   const char *never)
{
    BrowserManager::GetInstance()->SetRateMeTexts(message, title, rateNow, later, never);
}

} }
