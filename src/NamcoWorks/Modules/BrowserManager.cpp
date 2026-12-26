// NamcoWorks::Modules::BrowserManager, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Modules/BrowserManager.h"
#include "Platform/JavaBridge.h"

namespace NamcoWorks { namespace Modules {

using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;

BrowserManager *BrowserManager::_instance;
BrowserManager *BrowserManager::m_pKernelModuleInst;
ClassDesc *BrowserManager::CD;

// 0x35d3e0
BrowserManager::BrowserManager()
    : m_szMessage(nullptr), m_szTitle(nullptr), m_szRateNow(nullptr), m_szLater(nullptr), m_szNever(nullptr)
{
    if (_instance == nullptr) {
        _instance = this;
    }
    m_pKernelModuleInst = this;
}

// 0x365048
BrowserManager::~BrowserManager()
{
    _instance = nullptr;
}

// 0x35d42c
void *BrowserManager::InstantiateClass()
{
    return new BrowserManager();
}

// 0x2b8058
ClassDesc *BrowserManager::GetCD()
{
    return CD;
}

// 0x361a14
bool BrowserManager::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359180
bool BrowserManager::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2ea5d0
BrowserManager *BrowserManager::GetInstance()
{
    return _instance;
}

// 0x2ea5e0: the pointers are kept, not copied
void BrowserManager::SetRateMeTexts(const char *message, const char *title, const char *rateNow, const char *later,
                                    const char *never)
{
    m_szMessage = message;
    m_szTitle = title;
    m_szRateNow = rateNow;
    m_szLater = later;
    m_szNever = never;
}

// 0x2ea5f8
void BrowserManager::PromptRateMe()
{
    JavaCallback_PromptRateMe(m_szMessage, m_szTitle, m_szRateNow, m_szLater, m_szNever);
}

} }
