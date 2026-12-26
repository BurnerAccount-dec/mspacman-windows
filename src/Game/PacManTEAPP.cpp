// PacManTEAPP, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/PacManTEAPP.h"
#include "Game/LoadingPage.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Application/Page.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"

using NamcoWorks::Grin::Desktop;
using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Reflection::nwObject;
using NamcoWorksApi::Threads::KrnThreadManager;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;

ClassDesc *PacManTEAPP::CD;

// inlined into InstantiateClass
PacManTEAPP::PacManTEAPP()
{
}

// 0x365808
PacManTEAPP::~PacManTEAPP()
{
}

// 0x3656bc
void *PacManTEAPP::InstantiateClass()
{
    return new PacManTEAPP();
}

// 0x2b38a4
ClassDesc *PacManTEAPP::GetCD()
{
    return CD;
}

// 0x363714
bool PacManTEAPP::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358d90
bool PacManTEAPP::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x423c20: the main window made, with what the first page needs loaded and that page set
int PacManTEAPP::Start()
{
    m_TimedWidgets = Array<Widget *>();
    m_TimedWidgetsLeft = Array<long long>();
    m_ObjectsToDelete = Array<nwObject *>();
    PacManTEWindow *window = new PacManTEWindow();
    m_pMainWindow = window;
    window->setPacManAppInstance(this);
    window->InitPacManTEWindowCritical();
    window->AttachToProcess(this);
    NamcoWorks::System::Rendering::Renderer::SetAutoMipMaps(false);
    return 0;
}

// 0x365b6c
int PacManTEAPP::Stop()
{
    UnregisterUserInterfaceElement(m_pMainWindow);
    delete m_pMainWindow;
    m_pMainWindow = nullptr;
    return 0;
}

// ---------------------------------------------------------------- pages

// 0x2cd5d0
bool PacManTEAPP::IsLoadingPageVisible()
{
    return m_pLoadingPage != nullptr && m_pLoadingPage->IsVisible();
}

// no function of its own in the game: the loading page while it is up, or else the page set last
NamcoWorks::Application::Page *PacManTEAPP::GetFrontPage()
{
    return IsLoadingPageVisible() ? m_pLoadingPage : m_pCurrentPage;
}

// no function of its own in the game: what every way back to another page ends with
void PacManTEAPP::LeaveGameplay()
{
    if (!m_pCurrentPage->IsKindOf((char *)"GamePage"))
        PacManTEWindow::GetInstance()->m_b6c3 = false;
}

// 0x3d1e2c: closes a modal page, or goes back to the page before
void PacManTEAPP::DoBackFromPage(Page *page, bool showLoading)
{
    if (page->IsModal())
        CloseModal(page);
    else
        RestorePreviousPage(showLoading);
    LeaveGameplay();
}

// 0x3d2dcc
void PacManTEAPP::NavigateBackToPage(ClassDesc *kind, bool showLoading)
{
    Game::NavigateBackToPage(kind, showLoading);
    LeaveGameplay();
}

// 0x3d34a4
void PacManTEAPP::NavigateBackToPageAndSetNewPage(ClassDesc *kind, Page *page, bool showLoading)
{
    Game::NavigateBackToPageAndSetNewPage(kind, page, showLoading);
    LeaveGameplay();
}

// ---------------------------------------------------------------- modal pages

// 0x346164: shown in the window's next update; a page already waiting is not added again
void PacManTEAPP::AddModalToShowQueue(Page *page)
{
    KrnThreadManager *threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr)
        threads->EnterCriticalSection("PMTEAPP_MUTEX");
    if (!m_ModalsToShow.Contains(page))
        m_ModalsToShow.Add(page);
    if (threads != nullptr)
        threads->LeaveCriticalSection("PMTEAPP_MUTEX");
}

// 0x38a5f8: from the last
void PacManTEAPP::AddModalsToDesktop()
{
    KrnThreadManager *threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr)
        threads->EnterCriticalSection("PMTEAPP_MUTEX");
    while (0 < m_ModalsToShow.m_nCount) {
        SetAndLoadModalPage(m_ModalsToShow[m_ModalsToShow.m_nCount - 1]);
        m_ModalsToShow.Pop();
    }
    if (threads != nullptr)
        threads->LeaveCriticalSection("PMTEAPP_MUTEX");
}

// 0x38a564: shown over the page in front, which stops taking input. It waits for the first 8 resources (the fonts).
void PacManTEAPP::SetAndLoadModalPage(Page *page)
{
    while (PacManTEWindow::GetInstance()->GetLoadedResourcesCounter() < 8) {
    }
    Desktop::m_pInstance->ShowModal(page, m_pMainWindow);
    GetFrontPage()->Enable(false);
    page->OnPageLoaded();
}

// 0x38a7d0: when it was the last one, the page under it takes input again
void PacManTEAPP::CloseModal(Page *page)
{
    if (!page->IsModal())
        return;
    AddObjecttoDelete(page);
    page->Enable(false);
    page->Show(false);
    Desktop::m_pInstance->RemoveFromModalList(page, m_pMainWindow);
    if (Desktop::m_pInstance->GetModalWidget() == nullptr) {
        GetFrontPage()->Enable(true);
        Desktop::m_pInstance->SetFocus(m_pCurrentPage);
    }
}

// ---------------------------------------------------------------- widgets shown for a time

// 0x2cd534
bool PacManTEAPP::AreTimedHoverWidgetsActive()
{
    return 0 < m_TimedWidgetsLeft.m_nCount;
}

// 0x342658: shown at once when it is the first and no achievement is being announced; otherwise it waits its turn
void PacManTEAPP::AddTimedHoverWidget(Widget *widget, int milliseconds)
{
    m_TimedWidgets.Add(widget);
    m_TimedWidgetsLeft.Add(milliseconds);
    widget->SetParent(Desktop::m_pInstance);
    bool now = widget == m_TimedWidgets[0] && !PacManTEWindow::IsAchievmentNotificationShowing();
    widget->Enable(now);
    widget->Show(now);
}

// 0x3424b0: deleted in the next frame
void PacManTEAPP::RemoveTimedHoverWidget(int index)
{
    if (index == -1)
        return;
    AddObjecttoDelete(m_TimedWidgets[index]);
    if (-1 < index) {
        m_TimedWidgets.RemoveAt(index, 1);
        m_TimedWidgetsLeft.RemoveAt(index, 1);
    }
}

// 0x342570
void PacManTEAPP::RemoveTimedHoverWidget(Widget *widget)
{
    RemoveTimedHoverWidget(m_TimedWidgets.Find(widget));
}

// 0x2cd544: hidden now, and out of time for the next update
void PacManTEAPP::RemoveTimedHoverWidgetOfType(ClassDesc *kind)
{
    for (int i = 0; i < m_TimedWidgets.m_nCount; i++) {
        if (m_TimedWidgets[i]->IsKindOf(kind)) {
            m_TimedWidgetsLeft[i] = -1;
            m_TimedWidgets[i]->Show(false);
        }
    }
}

// 0x347958: the ones shown lose the time passed and stay in front; one out of time makes room for the next. (The
// game removes by the positions found before any was removed, which only matters with two out of time at once.)
void PacManTEAPP::UpdateTimedHoverWidgets(long long ticks)
{
    Array<int> done;
    for (int i = 0; i < m_TimedWidgets.m_nCount; i++) {
        if (!m_TimedWidgets[i]->IsEnabled())
            continue;
        m_TimedWidgetsLeft[i] = m_TimedWidgetsLeft[i] - ticks;
        if (m_TimedWidgetsLeft[i] < 0)
            done.Add(i);
        else
            m_TimedWidgets[i]->BringToFront();
    }
    for (int i = 0; i < done.m_nCount; i++)
        RemoveTimedHoverWidget(done[i]);
    if (0 < m_TimedWidgets.m_nCount) {
        Widget *next = m_TimedWidgets[0];
        if (!next->IsEnabled() && !PacManTEWindow::IsAchievmentNotificationShowing()) {
            next->Enable(true);
            next->Show(true);
            next->BringToFront();
        }
    }
}

// ---------------------------------------------------------------- objects to delete

// 0x341570
void PacManTEAPP::AddObjecttoDelete(nwObject *object)
{
    if (!m_ObjectsToDelete.Contains(object))
        m_ObjectsToDelete.Add(object);
}

// 0x34145c
void PacManTEAPP::FreeObjectsToDelete()
{
    for (int i = 0; i < m_ObjectsToDelete.m_nCount; i++) {
        delete m_ObjectsToDelete[i];
        m_ObjectsToDelete[i] = nullptr;
    }
    m_ObjectsToDelete.Clear();
}
