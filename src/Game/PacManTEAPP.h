// PacManTEAPP (libfmk.so, arm64): the game's process. It makes the main window, moves between pages, and keeps the
// pages waiting to be shown over the others, the widgets shown for a time, and the objects to delete next frame.
#pragma once
#include "NamcoWorks/Application/Game.h"

class PacManTEAPP : public NamcoWorks::Application::Game
{
public:
    typedef NamcoWorks::Application::Page Page;
    typedef NamcoWorks::System::Reflection::ClassDesc ClassDesc;

    NamcoWorksApi::Types::Array<NamcoWorks::System::Reflection::nwObject *> m_ObjectsToDelete;  // 0xb8
    NamcoWorksApi::Types::Array<NamcoWorks::Grin::Widget *> m_TimedWidgets;     // 0xe8: shown one after another
    NamcoWorksApi::Types::Array<long long> m_TimedWidgetsLeft;                  // 0x118: milliseconds each has left
    NamcoWorksApi::Types::Array<Page *> m_ModalsToShow;                         // 0x148: filled from any thread

    static ClassDesc *CD;

    PacManTEAPP();
    ~PacManTEAPP() override;
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    int Start() override;
    int Stop() override;

    bool IsLoadingPageVisible();
    void DoBackFromPage(Page *page, bool showLoading);
    void NavigateBackToPage(ClassDesc *kind, bool showLoading);
    void NavigateBackToPageAndSetNewPage(ClassDesc *kind, Page *page, bool showLoading);

    void AddModalToShowQueue(Page *page);
    void AddModalsToDesktop();
    void SetAndLoadModalPage(Page *page);
    void CloseModal(Page *page);

    bool AreTimedHoverWidgetsActive();
    void AddTimedHoverWidget(NamcoWorks::Grin::Widget *widget, int milliseconds);
    void RemoveTimedHoverWidget(int index);
    void RemoveTimedHoverWidget(NamcoWorks::Grin::Widget *widget);
    void RemoveTimedHoverWidgetOfType(ClassDesc *kind);
    void UpdateTimedHoverWidgets(long long ticks);

    void AddObjecttoDelete(NamcoWorks::System::Reflection::nwObject *object);
    void FreeObjectsToDelete();

private:
    Page *GetFrontPage();
    void LeaveGameplay();
};
