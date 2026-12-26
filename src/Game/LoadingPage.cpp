// LoadingPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/LoadingPage.h"
#include "NamcoWorks/Application/Game.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"

using NamcoWorks::Application::Page;
using NamcoWorks::System::IO::FileDescriptor;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Resources::ResourceItem;
using NamcoWorks::System::Resources::ResourceManager;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;

ClassDesc *LoadingPage::CD;

// 0x3d1b60: named Page, captioned LoadingPage, hidden. Not set by the game (whatever operator new left): the
// counts, the pages: 0 here
LoadingPage::LoadingPage()
    : Page("Page"), m_nSteps(0), m_nStep(0), m_nOldResources(0), m_nNewResources(0), m_pOldPage(nullptr),
      m_pNewPage(nullptr)
{
    m_PagesLayoutOffsets = nwRectT<int>();
    SetCaption(StringUTF8(GetDescription()));
    Show(false);
    m_bShowLoading = false;
    int zero = 0;
    m_PagesLayoutOffsets = nwRectT<int>(zero, zero, zero, zero);
}

// 0x3d1cd0
void *LoadingPage::InstantiateClass()
{
    return new LoadingPage();
}

// 0x2b3884
ClassDesc *LoadingPage::GetCD()
{
    return CD;
}

// 0x360a54
bool LoadingPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3540fc
bool LoadingPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3d36ac
LoadingPage::~LoadingPage()
{
}

// 0x32a768
String LoadingPage::GetDescription()
{
    return String("LoadingPage");
}

// 0x3d91f0: steps until one ends the frame
int LoadingPage::OnUpdate(long long ticks)
{
    while (!AllowNextFrame(ticks)) {
    }
    return 0;
}

// 0x2b4850: nothing is drawn
void LoadingPage::OnPaint(NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::Grin::Appearance *appearance)
{
}

// 0x30e06c
void LoadingPage::ShowLoading(bool show)
{
    m_bShowLoading = show;
}

// 0x38ea20: shown and enabled on the main window (inside the offsets, with the focus), the old page disabled. The
// resource list would hold the old page's resources and then the new one's, but both counts are 0.
void LoadingPage::SetPages(Page *oldPage, Page *newPage)
{
    Show(true);
    Enable(true);
    m_nStep = 0;
    m_nSteps = 0;
    m_nOldResources = 0;
    m_nNewResources = 0;
    m_pOldPage = oldPage;
    m_pNewPage = newPage;
    if (oldPage != nullptr) {
        oldPage->Enable(false);
    }
    m_nSteps = m_nOldResources + m_nNewResources;
    m_Resources.Resize((unsigned int)(m_nOldResources + m_nNewResources));
    int left = m_PagesLayoutOffsets.left;
    int top = m_PagesLayoutOffsets.top;
    NamcoWorks::Grin::Widget *window = m_pGame->m_pMainWindow;
    int width = ((window->m_Layout.right - window->m_Layout.left) - left) - m_PagesLayoutOffsets.right;
    int height = ((window->m_Layout.bottom - window->m_Layout.top) - top) - m_PagesLayoutOffsets.bottom;
    SetParent(window);
    SetPosition(left, top);
    SetSize(width, height);
    SetFocus();
    FileDescriptor unused;
    ResourceItem *item = nullptr;
    while (m_nStep < m_nSteps) {
        int step = m_nStep;
        if (step < 0) {
            item = ResourceManager::m_pKernelModuleInst->GetResource(m_pOldPage->m_ExtraResources[step]);
            item->m_nLoadCount = item->m_nLoadCount - 1;
            m_Resources.SetAt(m_nStep, item);
            m_nStep = m_nStep + 1;
            if (item->m_nLoadCount == -1) {
                item->m_nLoadCount = 0;
            }
        } else if (step < m_nOldResources) {
            m_Resources.SetAt(step, item);
            m_nStep = m_nStep + 1;
            if (item->m_nLoadCount == -1) {
                item->m_nLoadCount = 0;
            }
        } else {
            m_Resources.SetAt(step, item);
            m_nStep = m_nStep + 1;
        }
    }
    m_nStep = 0;
}

// 0x3d8f60: one resource unloaded (an old page's) or loaded (a new page's) a step; when they are done, the new page
// goes on screen in place of this one (in the history unless it is the old page), the old one is unloaded, and the
// pages waiting are deleted. A step ends the frame only when the loading shows, or a resource still in use is passed.
bool LoadingPage::AllowNextFrame(long long ticks)
{
    int step = m_nStep;
    if (m_nSteps <= step) {
        if (m_pNewPage != m_pOldPage) {
            m_pGame->AddPageToStateArray(m_pNewPage);
        }
        int left = m_PagesLayoutOffsets.left;
        int top = m_PagesLayoutOffsets.top;
        NamcoWorks::Grin::Widget *window = m_pGame->m_pMainWindow;
        int width = ((window->m_Layout.right - window->m_Layout.left) - left) - m_PagesLayoutOffsets.right;
        int height = ((window->m_Layout.bottom - window->m_Layout.top) - top) - m_PagesLayoutOffsets.bottom;
        m_pNewPage->SetParent(window);
        m_pNewPage->SetPosition(left, top);
        m_pNewPage->SetSize(width, height);
        m_pNewPage->SetFocus();
        m_pNewPage->Enable(true);
        m_pNewPage->Show(true);
        Hide();
        Enable(false);
        m_bShowLoading = false;
        if (m_pOldPage != nullptr) {
            m_pOldPage->Hide();
            m_pOldPage->DeleteAllChildren();
            m_pOldPage->m_ExtraResources.Clear();
        }
        m_pNewPage->OnPageLoaded();
        m_pNewPage->Deserialize();
        m_pNewPage->OnPostLoad();
        while (m_pGame->m_PagesToDelete.m_nCount != 0) {
            Page *page = m_pGame->m_PagesToDelete[m_pGame->m_PagesToDelete.m_nCount - 1];
            m_pGame->m_PagesToDelete.Pop();
            if (page != nullptr) {
                delete page;
            }
        }
        return true;
    }
    ResourceItem *item = m_Resources[step];
    if (item != nullptr && item->m_nLoadCount != 0) {
        m_nStep = step + 1;
        return true;
    }
    if (step < m_nOldResources) {
        ResourceManager::m_pKernelModuleInst->UnloadResource(item);
        item->m_nLoadCount = -1;
    } else if (step < m_nOldResources + m_pNewPage->m_ExtraResources.m_nCount) {
        FileDescriptor file(m_pNewPage->m_ExtraResources[step - m_nOldResources]);
        ResourceManager::m_pKernelModuleInst->LoadResource(file, true);
    }
    m_nStep = m_nStep + 1;
    return m_bShowLoading;
}

// 0x30e074
void LoadingPage::SetPagesLayoutOffsets(int left, int top, int right, int bottom)
{
    m_PagesLayoutOffsets.left = left;
    m_PagesLayoutOffsets.top = top;
    m_PagesLayoutOffsets.right = right;
    m_PagesLayoutOffsets.bottom = bottom;
}

// 0x318bd0
nwRectT<int> LoadingPage::GetPagesLayoutOffsets()
{
    nwRectT<int> offsets;
    offsets.Set(m_PagesLayoutOffsets);
    return offsets;
}
