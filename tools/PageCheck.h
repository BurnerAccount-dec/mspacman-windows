// apktest: a scripted run of pages and the game process: pages made, given resources and shown through the loading
// page, the history of pages (set, restored, navigated back to by kind, replaced), the pages to delete, a page's
// size following its parent, its saved file name, and the registry's keys (ints, strings and widget layouts written,
// read and deleted), on the stand-in desktop and appearance of the layers check. The summary matches the one the
// game's own code gives for the same script. Painting is left out, and the main window is one the script makes (the
// game's is made full screen on the desktop, which the stand-in is not), and so is the game's loading page.
#pragma once
#include "StandardCheck.h"
#include "NamcoWorks/Application/Game.h"
#include "NamcoWorks/Application/Page.h"
#include "Game/LoadingPage.h"
#include "NamcoWorks/Modules/Registry/nwRegistry.h"

namespace PageCheck {

using namespace LayersCheck;
using StandardCheck::IX;
using StandardCheck::reg;
using Modules::Registry::RegistryUIHelper;

// the pages the script makes log their deletion and resizes, as the game's do when they are in the script's list
static void forget(Widget *w) { StandardCheck::forget(w); }
struct XPage : Application::Page {
    XPage(const char *n) : Page(n) {}
    ~XPage() override { forget(this); }
    void OnResize() override { if (I(this) >= 0) L("Z %d", I(this)); Page::OnResize(); }
    void OnParentResized() override
    {
        Container *parent = GetParent();
        SetPosition(0, 0);
        if (parent != nullptr) {
            Widget *widget = (Widget *)parent;
            SetSize(widget->m_Layout.right - widget->m_Layout.left, widget->m_Layout.bottom - widget->m_Layout.top);
        }
        if (I(this) >= 0) L("Q %d", I(this));
        Widget::OnParentResized();
    }
};
struct XDummyPage : Application::DummyPage {
    ~XDummyPage() override { forget(this); }
    void OnResize() override { if (I(this) >= 0) L("Z %d", I(this)); DummyPage::OnResize(); }
    void OnParentResized() override
    {
        Container *parent = GetParent();
        SetPosition(0, 0);
        if (parent != nullptr) {
            Widget *widget = (Widget *)parent;
            SetSize(widget->m_Layout.right - widget->m_Layout.left, widget->m_Layout.bottom - widget->m_Layout.top);
        }
        if (I(this) >= 0) L("Q %d", I(this));
        Widget::OnParentResized();
    }
};
struct XLoadingPage : LoadingPage {
    ~XLoadingPage() override { forget(this); }
    void OnResize() override { if (I(this) >= 0) L("Z %d", I(this)); LoadingPage::OnResize(); }
    void OnParentResized() override
    {
        Container *parent = GetParent();
        SetPosition(0, 0);
        if (parent != nullptr) {
            Widget *widget = (Widget *)parent;
            SetSize(widget->m_Layout.right - widget->m_Layout.left, widget->m_Layout.bottom - widget->m_Layout.top);
        }
        if (I(this) >= 0) L("Q %d", I(this));
        Widget::OnParentResized();
    }
};

static std::vector<Application::Game *> games;
static Modules::Registry::nwRegistry *registry;

static int GI(const void *p)
{
    if (!p) return -1;
    for (size_t i = 0; i < games.size(); i++) if (games[i] == p) return (int)i;
    return -2;
}
static System::Reflection::ClassDesc *Kind(int k)
{
    System::Reflection::ClassDesc *c[] = {Application::Page::CD, Application::DummyPage::CD, LoadingPage::CD, Standard::Window::CD};
    return c[k];
}
static std::string List(NamcoWorksApi::Types::Array<Application::Page *> &a)
{
    std::string r;
    for (int i = 0; i < a.m_nCount; i++) { char b[16]; snprintf(b, sizeof b, i ? ",%d" : "%d", I(a[i])); r += b; }
    return r;
}

static void Op(int op, int a, int b, int c, int d, int e, int f, const char *s)
{
    if (a == -4 && !games.empty()) a = IX((Widget *)games[0]->m_pLoadingPage);
    if (c == -4 && !games.empty()) c = IX((Widget *)games[0]->m_pLoadingPage);
    if (a == -3) a = (int)items.size() - 1;
    if (op < 180) {
        if (op == 166) return;      // a font for painting, which is left out
        StandardCheck::Op(op, a, b, c, d, e, f, s);
        return;
    }
    if (c == -3) c = (int)items.size() - 1;
    Widget *A = a >= 0 && a < (int)items.size() ? items[a] : nullptr;
    Widget *C = c >= 0 && c < (int)items.size() ? items[c] : nullptr;
    Application::Game *G = a >= 0 && a < (int)games.size() ? games[a] : nullptr;
    Application::Page *P = (Application::Page *)A;
    LoadingPage *LP = (LoadingPage *)A;
    switch (op) {
    case 180:
        if (b == 3) {
            games.push_back(new Application::Game());
            L("NG %d", (int)games.size() - 1);
        } else {
            Widget *w = b == 0 ? (Widget *)new XPage(s) : (b == 1 ? (Widget *)new XDummyPage() : (Widget *)new XLoadingPage());
            L("N %d", reg(w));
        }
        break;
    case 181:
        if (b == 1) {
            std::string hist = List(G->m_History);
            int lp = I((Widget *)G->m_pLoadingPage);
            int cur = I(G->m_pCurrentPage);
            std::string del = List(G->m_PagesToDelete);
            int win = IX(G->m_pMainWindow);
            std::string ui;
            for (int i = 0; i < G->m_UserInterface.m_nCount; i++) { char k[16]; snprintf(k, sizeof k, i ? ",%d" : "%d", I((Widget *)G->m_UserInterface[i])); ui += k; }
            L("GM %d hist=%s lp=%d cur=%d del=%s win=%d ui=%s", a, hist.c_str(), lp, cur, del.c_str(), win, ui.c_str());
        } else {
            char q[600];
            int k = snprintf(q, sizeof q, "PG %d game=%d extra=%d src=%s", a, GI(P->m_pGame), P->m_ExtraResources.m_nCount, P->m_sSourceFile.m_sValue.c_str());
            if (A->IsKindOf(LoadingPage::CD))
                snprintf(q + k, sizeof q - k, " LP steps=%d,%d,%d,%d old=%d new=%d show=%d res=%d off=%d,%d,%d,%d", LP->m_nSteps, LP->m_nStep, LP->m_nOldResources,
                         LP->m_nNewResources, I(LP->m_pOldPage), I(LP->m_pNewPage), LP->m_bShowLoading, LP->m_Resources.m_nCount, LP->m_PagesLayoutOffsets.left,
                         LP->m_PagesLayoutOffsets.top, LP->m_PagesLayoutOffsets.right, LP->m_PagesLayoutOffsets.bottom);
            L("%s", q);
            L("C %d %s", a, A->GetDescription().c_str());
        }
        break;
    case 182:
        switch (b) {
        case 1: G->SetPage((Application::Page *)C, d & 1); break;
        case 2: G->RestorePreviousPage(d & 1); break;
        case 3: G->NavigateBackToPage(Kind(c), d & 1); break;
        case 4: G->NavigateBackToPageAndSetNewPage(Kind(d), (Application::Page *)C, e & 1); break;
        case 5: L("IH %d", G->IsPageInHistory(Kind(c))); break;
        case 6: L("GH %d", IX(G->GetPageFromHistory(Kind(c)))); break;
        case 7: L("PP %d", IX(G->PopPage())); break;
        case 8: G->AddPageToHistory((Application::Page *)C); break;
        case 9: G->AddPageToStateArray((Application::Page *)C); break;
        case 10: G->ClearPageHistory(); break;
        case 11: G->ClearAllPagesToDelete(); break;
        case 12: L("SP %d", G->Stop()); break;
        case 13: L("AW %d", IX(G->GetAttachedWidget())); break;
        case 15: L("MW %d", IX(G->GetMainWindow())); break;
        }
        break;
    case 183:
        switch (b) {
        case 0: L("PU %d", P->OnUpdate(c)); break;
        case 2: P->OnParentResized(); break;
        case 3: P->DeleteAllChildren(); break;
        case 4: P->SetExtraResources(); break;
        case 5: L("FN %s", P->GetSerializedPageFileName().c_str()); break;
        case 6: P->Serialize(); break;
        case 7: P->Deserialize(); break;
        case 8: L("UL %d", P->UseLoadingPage()); break;
        case 9: P->OnPageLoaded(); break;
        case 10: P->OnPageUnloaded(); break;
        case 11: P->OnPostLoad(); break;
        case 12: L("SS %d", P->GetSerializedPageStream() ? -2 : -1); break;
        case 13: P->SetGameInstance(c >= 0 && c < (int)games.size() ? games[c] : nullptr); break;
        case 14: { System::IO::FileDescriptor file(s); P->m_ExtraResources.Add(file); break; }
        }
        break;
    case 184:
        switch (b) {
        case 0: L("AN %d", LP->AllowNextFrame(c)); break;
        case 1: LP->ShowLoading(c & 1); break;
        case 2: LP->SetPages((Application::Page *)C, (Application::Page *)(d >= 0 && d < (int)items.size() ? items[d] : nullptr)); break;
        case 3: LP->SetPagesLayoutOffsets(c, d, e, f); break;
        case 4: { nwRectT<int> r = LP->GetPagesLayoutOffsets(); L("OF %d %d %d %d", r.left, r.top, r.right, r.bottom); break; }
        }
        break;
    case 185:
        switch (b) {
        case 0: registry = new Modules::Registry::nwRegistry(); break;
        case 1: Modules::Registry::nwRegistry::m_pKernelModuleInst = c ? registry : nullptr; break;
        case 2: RegistryUIHelper::WriteInt32(s, c); break;
        case 3: L("RI %d", RegistryUIHelper::ReadInt32(s)); break;
        case 4: { std::string r(s); r = std::string(r.rbegin(), r.rend()) + "x"; RegistryUIHelper::WriteString(s, r.c_str()); break; }
        case 5: L("RS %s", RegistryUIHelper::ReadString(s).c_str()); break;
        case 6: RegistryUIHelper::WriteWidgetLayout(s, A); break;
        case 7: RegistryUIHelper::ReadWidgetLayout(s, A); break;
        case 8: registry->DeleteKey(s); break;
        case 9: {
            std::string r;
            for (int i = 0; i < registry->m_Keys.m_nCount; i++) {
                char k[300];
                snprintf(k, sizeof k, i ? ",%s:%d" : "%s:%d", registry->m_Keys[i]->c_str(), registry->m_Keys[i]->m_pStream->Size());
                r += k;
            }
            L("RK mod=%d %s", registry->m_bModified, r.c_str());
            break;
        }
        case 10: L("RO %d", RegistryUIHelper::OpenKey(s, (NamcoWorksApi::Streams::Stream::OpenMode)c) ? 1 : 0); break;
        case 11: { NamcoWorksApi::Types::Array<Modules::Registry::nwRegistryKey *> k = registry->GetAllKeys(); L("GK %d", k.m_nCount); break; }
        }
        break;
    case 188: G->m_pMainWindow = C; break;
    case 189: G->m_pLoadingPage = new XLoadingPage(); G->m_pLoadingPage->SetGameInstance(G); break;
    }
}

static const Step script[] = {
    {0, -1, 0, 0, 0, 0, 0, "Root"}, {180, -1, 3, 0, 0, 0, 0, ""}, {181, 0, 1, 0, 0, 0, 0, ""},
    {140, -1, 0, 0, 0, 0, 0, "Win"}, {188, 0, 0, -3, 0, 0, 0, ""}, {181, 0, 1, 0, 0, 0, 0, ""},
    {182, 0, 15, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {180, -1, 0, 0, 0, 0, 0, "MenuMainPage"},
    {181, -3, 0, 0, 0, 0, 0, ""}, {183, -3, 8, 0, 0, 0, 0, ""}, {183, -3, 5, 0, 0, 0, 0, ""},
    {183, -3, 12, 0, 0, 0, 0, ""}, {183, -3, 6, 0, 0, 0, 0, ""}, {183, -3, 7, 0, 0, 0, 0, ""},
    {189, 0, 0, 0, 0, 0, 0, ""}, {182, 0, 1, 2, 1, 0, 0, ""}, {181, 0, 1, 0, 0, 0, 0, ""},
    {181, -4, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {183, -4, 0, 16, 0, 0, 0, ""},
    {181, 0, 1, 0, 0, 0, 0, ""}, {181, -4, 0, 0, 0, 0, 0, ""}, {181, 2, 0, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {180, -1, 1, 0, 0, 0, 0, ""}, {183, -3, 14, 0, 0, 0, 0, "generic/a.png"},
    {183, -3, 14, 0, 0, 0, 0, "b.dat"}, {181, -3, 0, 0, 0, 0, 0, ""}, {182, 0, 1, -3, 0, 0, 0, ""},
    {181, 0, 1, 0, 0, 0, 0, ""}, {181, -4, 0, 0, 0, 0, 0, ""}, {184, -4, 4, 0, 0, 0, 0, ""},
    {184, -4, 3, 5, 6, 7, 8, ""}, {184, -4, 4, 0, 0, 0, 0, ""}, {184, -4, 0, 3, 0, 0, 0, ""},
    {181, 0, 1, 0, 0, 0, 0, ""}, {181, 4, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {180, -1, 0, 0, 0, 0, 0, "Third"}, {182, 0, 1, -3, 1, 0, 0, ""}, {184, -4, 0, 0, 0, 0, 0, ""},
    {181, 0, 1, 0, 0, 0, 0, ""}, {182, 0, 13, 0, 0, 0, 0, ""}, {182, 0, 5, 0, 0, 0, 0, ""},
    {182, 0, 5, 2, 0, 0, 0, ""}, {182, 0, 6, 1, 0, 0, 0, ""}, {182, 0, 6, 0, 0, 0, 0, ""},
    {182, 0, 2, 0, 0, 0, 0, ""}, {181, 0, 1, 0, 0, 0, 0, ""}, {183, -4, 0, 5, 0, 0, 0, ""},
    {181, 0, 1, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {182, 0, 11, 0, 0, 0, 0, ""},
    {181, 0, 1, 0, 0, 0, 0, ""}, {180, -1, 0, 0, 0, 0, 0, "P4"}, {182, 0, 1, -3, 0, 0, 0, ""},
    {183, -4, 0, 1, 0, 0, 0, ""}, {180, -1, 1, 0, 0, 0, 0, ""}, {182, 0, 1, -3, 0, 0, 0, ""},
    {183, -4, 0, 1, 0, 0, 0, ""}, {181, 0, 1, 0, 0, 0, 0, ""}, {182, 0, 3, 1, 0, 0, 0, ""},
    {181, 0, 1, 0, 0, 0, 0, ""}, {183, -4, 0, 1, 0, 0, 0, ""}, {181, 0, 1, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {182, 0, 11, 0, 0, 0, 0, ""}, {180, -1, 0, 0, 0, 0, 0, "P5"},
    {182, 0, 4, -3, 0, 0, 0, ""}, {181, 0, 1, 0, 0, 0, 0, ""}, {183, -4, 0, 1, 0, 0, 0, ""},
    {181, 0, 1, 0, 0, 0, 0, ""}, {182, 0, 11, 0, 0, 0, 0, ""}, {181, 0, 1, 0, 0, 0, 0, ""},
    {180, -1, 0, 0, 0, 0, 0, "Loose"}, {182, 0, 8, -3, 0, 0, 0, ""}, {182, 0, 9, -3, 0, 0, 0, ""},
    {181, 0, 1, 0, 0, 0, 0, ""}, {182, 0, 7, 0, 0, 0, 0, ""}, {182, 0, 7, 0, 0, 0, 0, ""},
    {182, 0, 13, 0, 0, 0, 0, ""}, {182, 0, 10, 0, 0, 0, 0, ""}, {181, 0, 1, 0, 0, 0, 0, ""},
    {166, -3, 2, 0, 0, 0, 0, ""}, {6, -3, 0, 0, 300, 200, 0, ""},
    {28, -3, 0, 0, 0, 0, 0, "A rather long caption for a page, much too long"}, {6, -3, 0, 0, 40, 30, 0, ""},
    {183, -3, 2, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {183, -3, 9, 0, 0, 0, 0, ""},
    {183, -3, 10, 0, 0, 0, 0, ""}, {183, -3, 11, 0, 0, 0, 0, ""}, {183, -3, 4, 0, 0, 0, 0, ""},
    {183, -3, 13, 0, 0, 0, 0, ""}, {181, -3, 0, 0, 0, 0, 0, ""}, {183, -3, 3, 0, 0, 0, 0, ""},
    {180, -1, 2, 0, 0, 0, 0, ""}, {181, -3, 0, 0, 0, 0, 0, ""}, {184, -3, 1, 1, 0, 0, 0, ""},
    {183, -3, 13, 0, 0, 0, 0, ""}, {184, -3, 2, -1, 2, 0, 0, ""}, {181, -3, 0, 0, 0, 0, 0, ""},
    {184, -3, 0, 1, 0, 0, 0, ""}, {181, -3, 0, 0, 0, 0, 0, ""}, {185, -1, 0, 0, 0, 0, 0, ""},
    {185, -1, 10, 0, 0, 0, 0, "k"}, {185, -1, 1, 1, 0, 0, 0, ""}, {185, -1, 3, 0, 0, 0, 0, "k"},
    {185, -1, 2, 77, 0, 0, 0, "K1"}, {185, -1, 3, 0, 0, 0, 0, "k1"}, {185, -1, 9, 0, 0, 0, 0, ""},
    {185, -1, 4, 0, 0, 0, 0, "Name"}, {185, -1, 5, 0, 0, 0, 0, "name"}, {185, -1, 5, 0, 0, 0, 0, "none"},
    {185, -1, 2, -5, 0, 0, 0, "K1"}, {185, -1, 3, 0, 0, 0, 0, "K1"}, {185, -1, 9, 0, 0, 0, 0, ""},
    {185, -1, 6, 0, 0, 0, 0, "Game window"}, {185, -1, 9, 0, 0, 0, 0, ""}, {185, -1, 11, 0, 0, 0, 0, ""},
    {185, -1, 10, 1, 0, 0, 0, "K1"}, {185, -1, 10, 2, 0, 0, 0, "K1"}, {185, -1, 8, 0, 0, 0, 0, "k1"},
    {185, -1, 9, 0, 0, 0, 0, ""}, {185, -1, 8, 0, 0, 0, 0, "nothing"}, {185, -1, 9, 0, 0, 0, 0, ""},
    {185, -1, 9, 0, 0, 0, 0, ""}, {180, -1, 0, 0, 0, 0, 0, "Last"}, {6, -3, 0, 0, 480, 320, 0, ""},
    {183, -3, 5, 0, 0, 0, 0, ""}, {183, -3, 6, 0, 0, 0, 0, ""}, {185, -1, 9, 0, 0, 0, 0, ""},
    {183, -3, 12, 0, 0, 0, 0, ""}, {183, -3, 7, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {185, -1, 1, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""}, {182, 0, 12, 0, 0, 0, 0, ""},
};

// on the layers check's stand-ins, with an event dispatcher (and a threads module when there is none) for the run;
// the games and the registry are deleted after it
static std::string Summary()
{
    System::Events::EventDispatcher *events = System::Kernel::Root::m_pEventDispatcher;
    System::Kernel::Root::m_pEventDispatcher = new System::Events::EventDispatcher();
    NamcoWorksApi::Threads::KrnThreadManager *threads = NamcoWorksApi::Threads::KrnThreadManager::m_pKernelModuleInst;
    NamcoWorksApi::Threads::KrnThreadManager *ownThreads = nullptr;
    if (threads == nullptr)
        ownThreads = new NamcoWorksApi::Threads::KrnThreadManager();
    std::string summary = RunWith(script, sizeof(script) / sizeof(script[0]), Op);
    for (Application::Game *game : games)
        delete game;    // its window, and the pages and loading page on it, went when the script stopped it
    games.clear();
    if (registry != nullptr) {
        registry->Stop();
        delete registry;
        registry = nullptr;
    }
    System::Kernel::Root::Events()->Update();
    System::Kernel::Root::Events()->Update();
    delete System::Kernel::Root::m_pEventDispatcher;
    System::Kernel::Root::m_pEventDispatcher = events;
    if (ownThreads != nullptr) {
        delete ownThreads;
        NamcoWorksApi::Threads::KrnThreadManager::m_pKernelModuleInst = threads;
    }
    return summary;
}

}
