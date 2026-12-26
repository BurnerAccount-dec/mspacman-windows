// NamcoWorks::Application::Game (libfmk.so, arm64): the base of the game's process. It keeps a main window, the
// history of pages shown (the last is the one on screen), the pages waiting to be deleted, and the loading page
// that moves from one page to the next.
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"

class LoadingPage;

namespace NamcoWorks { namespace Grin { class Widget; } }

namespace NamcoWorks { namespace Application {

class Page;

class Game : public System::Kernel::KernelProcess
{
public:
    NamcoWorksApi::Types::Array<Page *> m_History;          // 0x40: the pages shown, the last on screen
    LoadingPage *m_pLoadingPage;                            // 0x70: made by the first SetPage
    Page *m_pCurrentPage;                                   // 0x78: the page being set
    NamcoWorksApi::Types::Array<Page *> m_PagesToDelete;    // 0x80
    Grin::Widget *m_pMainWindow;                            // 0xb0

    static Game *m_pKernelModuleInst;
    static System::Reflection::ClassDesc *CD;

    Game();
    ~Game() override;
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    int Start() override;
    int Stop() override;
    int OnTick(long long ticks) override;

    void CreateMainWindow(NamcoWorksApi::Types::StringUTF8 caption, int width, int height);
    Grin::Widget *GetMainWindow();
    Page *GetAttachedWidget();
    void SetPage(Page *page, bool showLoading);
    void RestorePreviousPage(bool showLoading);
    void NavigateBackToPage(Page *page, bool showLoading);
    void NavigateBackToPage(System::Reflection::ClassDesc *kind, bool showLoading);
    void NavigateBackToPage(NamcoWorksApi::Types::String description, bool showLoading);
    void NavigateBackToPageAndSetNewPage(System::Reflection::ClassDesc *kind, Page *page, bool showLoading);
    bool IsPageInHistory(System::Reflection::ClassDesc *kind);
    Page *GetPageFromHistory(System::Reflection::ClassDesc *kind);
    Page *PopPage();
    void AddPageToHistory(Page *page);
    void AddPageToStateArray(Page *page);
    void ClearPageHistory();
    void ClearAllPagesToDelete();
};

} }
