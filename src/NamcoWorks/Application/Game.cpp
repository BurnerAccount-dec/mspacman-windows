// NamcoWorks::Application::Game, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Application/Game.h"
#include "NamcoWorks/Application/Page.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/Standard/Window.h"
#include "NamcoWorks/Modules/Registry/nwRegistry.h"
#include "Game/LoadingPage.h"

namespace NamcoWorks { namespace Application {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using Modules::Registry::RegistryUIHelper;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;

Game *Game::m_pKernelModuleInst;
ClassDesc *Game::CD;

// 0x36550c
Game::Game() : m_pMainWindow(nullptr)
{
    m_pKernelModuleInst = this;
    m_PagesToDelete = Array<Page *>(0);
    m_History = Array<Page *>(0);
    m_PagesToDelete = Array<Page *>(0);
    m_pCurrentPage = nullptr;
    m_pLoadingPage = nullptr;
}

// 0x3657e8
Game::~Game()
{
    m_pKernelModuleInst = nullptr;
}

// 0x365678
void *Game::InstantiateClass()
{
    return new Game();
}

// 0x2b3894
ClassDesc *Game::GetCD()
{
    return CD;
}

// 0x36369c
bool Game::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358dd8
bool Game::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x327c88
String Game::GetDescription()
{
    return String("Game");
}

// 0x3bc1dc
int Game::Start()
{
    StringUTF8 caption("Game Default Main Window");
    CreateMainWindow(caption, 500, 300);
    return 0;
}

// 0x3514bc: the main window's layout written to the registry, and the window deleted
int Game::Stop()
{
    RegistryUIHelper::WriteWidgetLayout("Game window", m_pMainWindow);
    if (m_pMainWindow != nullptr) {
        delete m_pMainWindow;
        m_pMainWindow = nullptr;
    }
    return 0;
}

// 0x300000
int Game::OnTick(long long ticks)
{
    return KernelDaemon::OnTick(ticks);
}

// 0x3bc0d4: a full screen window on the desktop, movable and without a title bar, with its layout from the registry
// (the size given is not used)
void Game::CreateMainWindow(StringUTF8 caption, int width, int height)
{
    Grin::Standard::Window *window = new Grin::Standard::Window("Window");
    m_pMainWindow = window;
    window->AttachToProcess(this);
    m_pMainWindow->SetCaption(caption);
    m_pMainWindow->m_Bits.m_Bytes[0] |= 2;
    m_pMainWindow->m_Bits.m_Bytes[1] &= 0xfe;
    m_pMainWindow->m_Bits.m_Bytes[0] |= 1;
    m_pMainWindow->m_Bits.Set(2, true);
    m_pMainWindow->Enable(true);
    RegistryUIHelper::ReadWidgetLayout("Game window", m_pMainWindow);
    m_pMainWindow->SetParent(Grin::Desktop::m_pInstance);
    Grin::Desktop::m_pInstance->SetFullScreen(m_pMainWindow, true);
    m_pMainWindow->Activate();
}

// 0x2dacc0
Grin::Widget *Game::GetMainWindow()
{
    return m_pMainWindow;
}

// 0x2daca0: the page on screen
Page *Game::GetAttachedWidget()
{
    Page *page = nullptr;
    if (m_History.m_nCount != 0) {
        page = m_History[m_History.m_nCount - 1];
    }
    return page;
}

// 0x3d1d14: the page's resources set, and the loading page (made on first use) moves from the page on screen to it
void Game::SetPage(Page *page, bool showLoading)
{
    page->SetGameInstance(this);
    Page *previous = nullptr;
    page->SetExtraResources();
    if (0 < m_History.m_nCount) {
        previous = m_History[m_History.m_nCount - 1];
    }
    if (m_pLoadingPage == nullptr) {
        m_pLoadingPage = new LoadingPage();
        m_pLoadingPage->SetGameInstance(this);
    }
    LoadingPage *loading = m_pLoadingPage;
    loading->ShowLoading(showLoading);
    loading->SetPages(previous, page);
    m_pCurrentPage = page;
}

// 0x3d1ddc: back to the page before the one on screen; the one on screen is deleted later
void Game::RestorePreviousPage(bool showLoading)
{
    SetPage(m_History[m_History.m_nCount - 2], showLoading);
    Page *page = PopPage();
    m_PagesToDelete.Add(page);
    PopPage();
}

// 0x3d2b9c: back to the page before the one on screen when its description is the page's. Only that page is
// looked at: with any other, the game loops forever
void Game::NavigateBackToPage(Page *page, bool showLoading)
{
    int steps = 0;
    int at = m_History.m_nCount - 2;
    Page *found = m_History[at];
    while (true) {
        steps++;
        bool same = found->GetDescription() == page->GetDescription();
        if (same) {
            break;
        }
        found = m_History[at];
    }
    SetPage(found, showLoading);
    int i = 0;
    do {
        i++;
        Page *popped = PopPage();
        m_PagesToDelete.Add(popped);
    } while (i != steps);
    PopPage();
}

// 0x3d2cf8: back to the last page of the kind before the one on screen; the pages after it are deleted later
void Game::NavigateBackToPage(ClassDesc *kind, bool showLoading)
{
    if (m_History.m_nCount < 2) {
        return;
    }
    int at = m_History.m_nCount - 2;
    int steps = 0;
    Page *found = m_History[at];
    while (true) {
        at--;
        steps++;
        if (found->IsKindOf(kind)) {
            break;
        }
        found = m_History[at];
    }
    SetPage(found, showLoading);
    int i = 0;
    do {
        i++;
        Page *popped = PopPage();
        m_PagesToDelete.Add(popped);
    } while (i != steps);
    PopPage();
}

// 0x3d3528: as for a page, by description: only the page before the one on screen is looked at
void Game::NavigateBackToPage(String description, bool showLoading)
{
    int steps = 0;
    int at = m_History.m_nCount - 2;
    Page *found = m_History[at];
    while (true) {
        steps++;
        bool same = found->GetDescription() == description;
        if (same) {
            break;
        }
        found = m_History[at];
    }
    SetPage(found, showLoading);
    int i = 0;
    do {
        i++;
        Page *popped = PopPage();
        m_PagesToDelete.Add(popped);
    } while (i != steps);
    PopPage();
}

// 0x3d33d4: the page set, and the pages after the last one of the kind (from the one on screen) deleted later
void Game::NavigateBackToPageAndSetNewPage(ClassDesc *kind, Page *page, bool showLoading)
{
    if (m_History.m_nCount < 1) {
        return;
    }
    int at = m_History.m_nCount - 1;
    int steps = 0;
    Page *found = m_History[at];
    while (true) {
        at--;
        if (found->IsKindOf(kind)) {
            break;
        }
        steps++;
        found = m_History[at];
    }
    SetPage(page, showLoading);
    for (int i = 0; i != steps; i++) {
        Page *popped = PopPage();
        m_PagesToDelete.Add(popped);
    }
}

// 0x2daa2c
bool Game::IsPageInHistory(ClassDesc *kind)
{
    for (int i = 0; i < m_History.m_nCount; i++) {
        Page *page = m_History[i];
        if (page != nullptr && page->IsKindOf(kind)) {
            return true;
        }
    }
    return false;
}

// 0x2daa90: the first page of the kind
Page *Game::GetPageFromHistory(ClassDesc *kind)
{
    for (int i = 0; i < m_History.m_nCount; i++) {
        Page *page = m_History[i];
        if (page != nullptr && page->IsKindOf(kind)) {
            return m_History[i];
        }
    }
    return nullptr;
}

// 0x346058: the page on screen taken off the history
Page *Game::PopPage()
{
    Page *page = nullptr;
    if (m_History.m_nCount != 0) {
        page = m_History[m_History.m_nCount - 1];
        m_History.Pop();
    }
    return page;
}

// 0x346280: on the main window, disabled and hidden
void Game::AddPageToHistory(Page *page)
{
    page->SetParent((Grin::Container *)m_pMainWindow);
    page->Enable(false);
    page->Hide();
    m_History.Add(page);
}

// 0x346340
void Game::AddPageToStateArray(Page *page)
{
    m_History.Add(page);
}

// 0x3462ec: every page to be deleted
void Game::ClearPageHistory()
{
    Page *page = PopPage();
    while (page != nullptr) {
        m_PagesToDelete.Add(page);
        page = PopPage();
    }
}

// 0x345ff4: from the last
void Game::ClearAllPagesToDelete()
{
    while (m_PagesToDelete.m_nCount != 0) {
        Page *page = m_PagesToDelete[m_PagesToDelete.m_nCount - 1];
        if (page != nullptr) {
            delete page;
            m_PagesToDelete[m_PagesToDelete.m_nCount - 1] = nullptr;
        }
        m_PagesToDelete.Pop();
    }
}

} }
