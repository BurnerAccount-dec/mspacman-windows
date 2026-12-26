// Starting and running the game, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/App.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/InputEvents.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Rendering/RenderContext.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorksApi/Streams/ApkManager.h"
#include "Platform/JavaBridge.h"
#include "Platform/Log.h"

using NamcoWorks::Grin::Desktop;
using NamcoWorks::Grin::TouchInputEvent;
using NamcoWorks::System::Configuration::DeviceProfile;
using NamcoWorks::System::Importers::FontTtf;
using NamcoWorks::System::Importers::TrueTypeFace;
using NamcoWorks::System::Kernel::Root;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorks::System::Resources::ResourceManager;
using NamcoWorksApi::Streams::ApkManager;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::String;

// 0x3835e8: the kernel logs the ones not rewritten yet as not loaded, and goes on without them
void LoadModulesAndProcesses()
{
    Root::LoadModule("KrnThreadManager");
    Root::LoadModule("ResourceManager");
    Root::LoadModules("TextManager;");
    int renderable = DeviceProfile::GetRenderableType();
    if (renderable == 1 || renderable == 2)
        Root::LoadModule("DefaultRendererOpenGL11");
    TrueTypeFace::LoadFreetypeLibrary("generic/fonts/minbase_chars.json");
    FontTtf::SetDPI(88);
    FontTtf::SetUseFixedDPI(true);
    Root::EnableUserInterface("Desktop");
    Root::LoadModule("ExternalLibraryManager");
    Root::LoadProcess("PacManTEAPP", false);
    Root::LoadModule("MyMazesEmbeddedManager");
    Root::LoadModule("LeaderboardSpecific");
    Root::LoadModule("Achievements");
    Root::LoadModule("Metrics");
    Root::LoadModule("Analyzer");
    Root::LoadModule("BrowserLaunch");
    Root::LoadModule("BrowserManager");
    Root::LoadModules("SerializerTool");
}

// 0x2ff40c
void StartModulesAndProcesses()
{
    Root::StartModules();
    Root::StartProcesses();
}

// 0x2f8578
void UnloadModulesAndProcesses()
{
    TrueTypeFace::UnloadFreetypeLibrary();
}

// 0x42c38c. (The game ends by making a folder on the device's memory card, only to log whether it could.)
void appInit(int width, int height)
{
    _nwKrnOutPrintfI("start appInit\n");
    ApkManager::m_pInstance->OpenAPK();
    _nwKrnOutPrintfI("App Init step %d", 1);
    Root::Start();
    DeviceProfile::m_nScreenWidth = width;
    DeviceProfile::m_nScreenHeight = height;
    LoadModulesAndProcesses();
    StartModulesAndProcesses();
    ResourceManager::m_pKernelModuleInst->GetFileSystem()->AddSearchPath(String("."), false);
    Desktop::m_pInstance->Show(true);
}

// 0x38c714
void appInitRenderer(int width, int height)
{
    DeviceProfile::m_nScreenWidth = width;
    DeviceProfile::m_nScreenHeight = height;
    if (Renderer::m_pKernelModuleInst != nullptr) {
        nwRectT<int> *rect = Renderer::m_pKernelModuleInst->GetDefaultRenderContext()->GetPresentRect();
        rect->right = rect->left + width;
        rect->bottom = rect->top + height;
    }
    if (Desktop::m_pInstance != nullptr) {
        Desktop::m_pInstance->SetSize(width, height);
        Desktop::m_pInstance->Show(true);
    }
}

// 0x42c6d8
void RunMain()
{
    Root::Tick();
    if (!Root::m_bNeedToShutdown)
        return;
    Root::Shutdown(true);
    UnloadModulesAndProcesses();
    delete ApkManager::m_pInstance;
    ApkManager::m_pInstance = nullptr;
    appDestroy(true);
}

// 0x35ea30
void appTouch(float x, float y, short index, int action)
{
    if (action < 0 || 2 < action || Root::Events() == nullptr)
        return;
    Root::Events()->BroadcastEvent(new TouchInputEvent(nullptr, (short)action, index, (short)(int)x, (short)(int)y));
}
