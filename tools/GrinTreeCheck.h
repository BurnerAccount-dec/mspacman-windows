// apktest: a scripted run of Grin items (Container, GrinItem, nwUID, EventHandlers, WidgetEvent): trees built, moved,
// renamed, searched, painted, touched, updated, saved, read back, merged and deleted. Test items log the calls the
// library makes to them; the summary matches the one the game's own Grin code gives for the same script.
#pragma once
#include "NamcoWorks/Grin/GrinItem.h"
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace GrinTreeCheck {

using namespace NamcoWorks;
using namespace NamcoWorks::Grin;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::Array;

static std::string out;
static std::map<Container *, int> idx;
static std::vector<Container *> items;
static std::vector<int> kinds;
static std::vector<bool> tested;
static std::map<int, int> touchRet, accelRet;
static std::vector<unsigned char> saved;
static bool logging = true;
static void L(const char *f, ...) { if (!logging) return; char b[4096]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); out += b; out += '\n'; }
static int I(Container *c) { if (!c) return -1; auto it = idx.find(c); return it == idx.end() ? -2 : it->second; }
static void unreg(Container *c) { auto it = idx.find(c); if (it != idx.end()) { items[it->second] = nullptr; idx.erase(it); } }

#define HOOKS \
    void OnParentChanged(Container *old) override { L("c %d %d", I(this), I(old)); BASE::OnParentChanged(old); } \
    void OnEnabled() override { L("e %d", I(this)); } \
    void OnItemAdded(Container *c) override { L("a %d %d", I(this), I(c)); } \
    void OnItemRemoved(Container *c) override { L("r %d %d", I(this), I(c)); } \
    int OnUpdate(long long) override { L("U %d", I(this)); return 1; }

struct TC : Container {
    typedef Container BASE;
    TC(const char *n) : Container(n) {}
    ~TC() override { L("D %d", I(this)); unreg(this); }
    HOOKS
};
struct TG : GrinItem {
    typedef GrinItem BASE;
    TG(const char *n) : GrinItem(n) {}
    ~TG() override { L("D %d", I(this)); unreg(this); }
    HOOKS
    void OnPaint(System::Rendering::Renderer *, Appearance *) override { L("P %d", I(this)); }
    void OnPrePaint(System::Rendering::Renderer *, Appearance *) override { L("p %d", I(this)); }
    void OnPostPaint(System::Rendering::Renderer *, Appearance *) override { L("q %d", I(this)); }
    bool OnTouch(TouchOutputEvent *) override { L("T %d", I(this)); return touchRet[I(this)] != 0; }
    bool OnAccelerometer() override { L("A %d", I(this)); return accelRet[I(this)] != 0; }
};
static int reg(Container *c, int kind, bool t) { int n = (int)items.size(); items.push_back(c); kinds.push_back(kind); tested.push_back(t); idx[c] = n; return n; }
static void regTree(Container *c)
{
    if (I(c) < 0) reg(c, c->IsKindOf(GrinItem::CD) ? 1 : 0, false);
    for (int i = 0; i < c->m_Children.m_nCount; i++) regTree(c->m_Children[i]);
    for (int i = 0; i < c->m_Siblings.m_nCount; i++) regTree(c->m_Siblings[i]);
}
static void handler(void *tag, void *item) { L("H %d %d", (int)(long long)tag, I((Container *)item)); }
static void handler0(void *tag) { L("H0 %d", (int)(long long)tag); }
static std::string list(Array<Container *> &a) { std::string s; for (int i = 0; i < a.m_nCount; i++) { if (i) s += ','; s += std::to_string(I(a[i])); } return s; }
static void dump()
{
    for (size_t n = 0; n < items.size(); n++) {
        Container *c = items[n];
        if (!c) continue;
        std::string s = "I " + std::to_string(n) + " uid=" + c->m_uidName.m_sValue.c_str() + " id=" + std::to_string(c->m_uidName.m_iIdentifier);
        s += " par=" + std::to_string(I(c->m_pParent)) + " ch=" + list(c->m_Children) + " own=" + std::to_string(I(c->m_pOwner)) + " sib=" + list(c->m_Siblings);
        char b[200]; snprintf(b, sizeof b, " en=%d d=%d proc=%d bits=%02x%02x n=%d", c->m_bEnabled.m_iValue, c->m_bDestroyed, c->m_iOwnerProcess, c->m_Bits.m_Bytes[7], c->m_Bits.m_Bytes[0], c->m_Bits.m_nBytes);
        s += b;
        if (kinds[n] == 1) {
            GrinItem *g = (GrinItem *)c;
            snprintf(b, sizeof b, " v=%d chk=%d rc=%d cap=", g->m_bVisible, g->m_bCheckingUID, g->m_ReadChildren.m_nCount);
            s += b; { const char *t = g->m_sCaption.c_str(); s += t ? t : ""; }
        }
        L("%s", s.c_str());
    }
    std::string s = "UIDS " + std::to_string(nwUID::m_pGlobalUIDs.m_nCount);
    for (int i = 0; i < nwUID::m_pGlobalUIDs.m_nCount; i++) { s += " "; s += nwUID::m_pGlobalUIDs[i].c_str(); }
    L("%s", s.c_str());
}

static void Op(int op, int a, int b, int c, const char *s)
{
    Container *A = a >= 0 && a < (int)items.size() ? items[a] : nullptr;
    Container *B = b >= 0 && b < (int)items.size() ? items[b] : nullptr;
    GrinItem *GA = (GrinItem *)A;
    switch (op) {
    case 0: { Container *n; if (a == 0) n = new TC(s); else n = new TG(s); int k = reg(n, a, true); L("N %d", k); break; }
    case 1: A->SetParent(B); break;
    case 2: A->SetOwner(B); break;
    case 3: A->Destroy(); break;
    case 4: A->Enable(b != 0); break;
    case 5: A->Disable(); break;
    case 6: L("R %d", A->Update(5)); break;
    case 7: delete A; break;
    case 8: GA->MoveUp(); break;
    case 9: GA->MoveDown(); break;
    case 10: GA->MoveBefore((GrinItem *)B); break;
    case 11: GA->MoveAfter((GrinItem *)B); break;
    case 12: GA->MoveToBack(); break;
    case 13: GA->BringToFront(); break;
    case 14: GA->SetCaption(StringUTF8(s)); break;
    case 15: A->m_uidName.Set(s); break;
    case 16: A->m_uidName.CreateFrom(s); break;
    case 17: A->m_uidName.FromString(s); break;
    case 18: L("F %d", I(A->FindChildByID(s))); break;
    case 19: L("F %d", I(A->GetChildByID(s))); break;
    case 20: L("F %d", I(GA->FindChildByName(s, b))); break;
    case 21: L("B %d", A->HasParent(B)); break;
    case 22: L("F %d", I(A->GetParentOfType(b ? GrinItem::CD : Container::CD))); break;
    case 23: { Array<Container *> f; A->FindChildByClass(b ? GrinItem::CD : Container::CD, f); L("L %s", list(f).c_str()); break; }
    case 24: GA->Paint(nullptr, nullptr); break;
    case 25: L("B %d", GA->DoTouchEvent((TouchOutputEvent *)0x1000)); break;
    case 26: touchRet[a] = b; accelRet[a] = c; break;
    case 27: L("B %d", GA->DoAccelerometerEvent()); break;
    case 28: GA->Show(b != 0); break;
    case 29: GA->Hide(); break;
    case 30: GA->SetVisible(b != 0); break;
    case 31: {
        NamcoWorksApi::Streams::MemStream st; st.Open(NamcoWorksApi::Streams::Stream::OPEN_WRITE);
        System::Reflection::nwObject::Serialize(A, &st);
        int n = st.Pos(); saved.assign(st.GetBuffer(), st.GetBuffer() + n);
        std::string h; char x[3]; for (int i = 0; i < n; i++) { snprintf(x, 3, "%02x", saved[i]); h += x; }
        L("S %d %s", n, h.c_str()); st.Close(); break; }
    case 32: {
        NamcoWorksApi::Streams::MemStream st(saved.data(), saved.size()); st.Open(NamcoWorksApi::Streams::Stream::OPEN_READ);
        Container *n = (Container *)System::Reflection::nwObject::Deserialize(&st);
        if (n) regTree(n);
        L("Z %d pos=%d", I(n), st.Pos()); break; }
    case 33: GA->MergeTree(B); break;
    case 34: A->m_iOwnerProcess = (unsigned char)b; break;
    case 35: L("O %d", A->GetOwnerProcess()); break;
    case 36: L("B %d", A->m_uidName.Equals(s)); break;
    case 37: L("B %d", A->m_uidName.HasPrefix(s)); break;
    case 38: L("B %d", A->m_uidName.IsSet()); break;
    case 39: case 40: case 46: case 47: {
        System::Events::EventHandlerClass *h = new System::Events::EventHandlerClass(); h->SetNull();
        h->m_pObject = (void *)(long long)b;
        if (c == 1) h->m_pfnHandle1 = handler; else h->m_pfnHandle = handler0;
        if (op == 39) A->m_OnDeleted += h; else if (op == 40) A->m_OnDeleted -= h; else delete h;
        L("h %d", A->m_OnDeleted.m_Handlers.m_nCount);
        if (op == 46) L("B %d", A->m_OnDeleted.DoHandle());
        if (op == 47) L("B %d", A->m_OnDeleted.DoHandle(A));
        break; }
    case 41: dump(); break;
    case 42: A->m_Bits.Set(GrinItem::BIT_NOT_SAVED, b != 0); break;
    case 43: A->DeleteAllChildren(); break;
    case 44: L("G %s", A->GetDescription().c_str()); break;
    case 45: {
        WidgetEvent ev(A, b, 0);
        if (c >= 0) ev.m_pParam2 = &items[c]->m_uidName;
        L("W %d %d %d %d", WidgetEvent::IsSelected(&ev, (Widget *)A), WidgetEvent::IsSelected(&ev, (Widget *)A, (char *)s),
          WidgetEvent::HasChangedCaption(&ev, (Widget *)A), WidgetEvent::HasLostFocus(&ev, A));
        L("W %d", WidgetEvent::IsSelected(&ev, (Widget *)B));
        break; }
    case 48: { StringUTF8 c = GA->GetCaption(); const char *t = c.c_str(); L("C %s", t ? t : ""); break; }
    case 49: L("V %d", GA->IsVisible()); break;
    }
}


struct Step { int op, a, b, c; const char *s; };
static const Step script[] = {
    {41, -1, -1, -1, ""}, {0, 0, -1, -1, "Root Container"}, {0, 1, -1, -1, "Main Menu"}, {0, 1, -1, -1, "Button"},
    {0, 1, -1, -1, "Button"}, {0, 1, -1, -1, ""}, {0, 0, -1, -1, ""}, {0, 1, -1, -1, "my button #2!"},
    {41, -1, -1, -1, ""}, {1, 1, 0, -1, ""}, {1, 2, 1, -1, ""}, {1, 3, 1, -1, ""}, {1, 4, 1, -1, ""},
    {1, 6, 1, -1, ""}, {41, -1, -1, -1, ""}, {14, 4, -1, -1, "Play Game"}, {14, 4, -1, -1, "Again"},
    {48, 4, -1, -1, ""}, {14, 2, -1, -1, "Button"}, {41, -1, -1, -1, ""}, {16, 5, -1, -1, ""}, {16, 4, -1, -1, ""},
    {15, 3, -1, -1, "BUTTON"}, {17, 6, -1, -1, "Button"}, {41, -1, -1, -1, ""}, {18, 0, -1, -1, "BUTTON"},
    {18, 0, -1, -1, "NOPE"}, {19, 1, -1, -1, "BUTTON"}, {19, 0, -1, -1, "BUTTON"}, {20, 1, 0, -1, "Again"},
    {20, 1, -1, -1, "Again"}, {20, 1, -2, -1, "Again"}, {41, -1, -1, -1, ""}, {21, 2, 0, -1, ""}, {21, 2, 1, -1, ""},
    {21, 0, 1, -1, ""}, {22, 2, 1, -1, ""}, {22, 2, 0, -1, ""}, {22, 0, 0, -1, ""}, {23, 0, 1, -1, ""},
    {23, 0, 0, -1, ""}, {23, 1, 1, -1, ""}, {36, 2, -1, -1, "BUTTON"}, {36, 2, -1, -1, "BUTTO"}, {36, 5, -1, -1, ""},
    {37, 2, -1, -1, "BUT"}, {37, 2, -1, -1, "TON"}, {37, 2, -1, -1, "BUTTONS"}, {37, 5, -1, -1, "X"},
    {38, 5, -1, -1, ""}, {38, 2, -1, -1, ""}, {8, 3, -1, -1, ""}, {41, -1, -1, -1, ""}, {8, 2, -1, -1, ""},
    {9, 2, -1, -1, ""}, {9, 6, -1, -1, ""}, {41, -1, -1, -1, ""}, {10, 6, 2, -1, ""}, {41, -1, -1, -1, ""},
    {10, 2, 3, -1, ""}, {41, -1, -1, -1, ""}, {11, 3, 6, -1, ""}, {11, 3, 3, -1, ""}, {41, -1, -1, -1, ""},
    {12, 6, -1, -1, ""}, {13, 2, -1, -1, ""}, {13, 2, -1, -1, ""}, {41, -1, -1, -1, ""}, {2, 5, 0, -1, ""},
    {2, 6, 0, -1, ""}, {41, -1, -1, -1, ""}, {12, 6, -1, -1, ""}, {13, 6, -1, -1, ""}, {41, -1, -1, -1, ""},
    {1, 6, 1, -1, ""}, {41, -1, -1, -1, ""}, {24, 1, -1, -1, ""}, {29, 3, -1, -1, ""}, {24, 1, -1, -1, ""},
    {28, 3, 1, -1, ""}, {30, 2, 0, -1, ""}, {24, 1, -1, -1, ""}, {49, 2, -1, -1, ""}, {30, 2, 1, -1, ""},
    {24, 4, -1, -1, ""}, {26, 3, 1, 0, ""}, {25, 1, -1, -1, ""}, {26, 3, 0, 1, ""}, {25, 1, -1, -1, ""},
    {27, 1, -1, -1, ""}, {5, 2, -1, -1, ""}, {25, 1, -1, -1, ""}, {27, 1, -1, -1, ""}, {4, 2, 1, -1, ""},
    {26, 4, 1, 1, ""}, {25, 1, -1, -1, ""}, {27, 1, -1, -1, ""}, {29, 1, -1, -1, ""}, {25, 1, -1, -1, ""},
    {28, 1, 1, -1, ""}, {6, 0, -1, -1, ""}, {5, 3, -1, -1, ""}, {6, 0, -1, -1, ""}, {4, 3, 1, -1, ""},
    {34, 2, 3, -1, ""}, {35, 2, -1, -1, ""}, {35, 4, -1, -1, ""}, {34, 1, 7, -1, ""}, {35, 4, -1, -1, ""},
    {34, 1, 255, -1, ""}, {35, 4, -1, -1, ""}, {35, 0, -1, -1, ""}, {44, 0, -1, -1, ""}, {44, 2, -1, -1, ""},
    {44, 5, -1, -1, ""}, {45, 2, 8000, 3, "BUTTON"}, {45, 2, 8000, 2, "BUTTON"}, {45, 2, 8010, -1, ""},
    {45, 2, 100001, -1, ""}, {45, 2, 7, -1, ""}, {39, 2, 11, 1, ""}, {39, 2, 12, 1, ""}, {47, 2, 99, 1, ""},
    {40, 2, 11, 1, ""}, {40, 2, 50, 1, ""}, {47, 2, 99, 1, ""}, {39, 4, 21, 1, ""}, {39, 5, 31, 0, ""},
    {39, 5, 32, 0, ""}, {46, 5, 33, 0, ""}, {40, 5, 31, 0, ""}, {46, 5, 33, 0, ""}, {40, 5, 32, 0, ""},
    {42, 3, 1, -1, ""}, {31, 1, -1, -1, ""}, {32, -1, -1, -1, ""}, {41, -1, -1, -1, ""}, {42, 3, 0, -1, ""},
    {31, 0, -1, -1, ""}, {32, -1, -1, -1, ""}, {41, -1, -1, -1, ""}, {0, 1, -1, -1, "Main Menu"},
    {0, 1, -1, -1, "Button"}, {0, 1, -1, -1, "Other"}, {1, 9, 8, -1, ""}, {1, 10, 8, -1, ""},
    {14, 9, -1, -1, "Merged"}, {41, -1, -1, -1, ""}, {33, 1, 8, -1, ""}, {41, -1, -1, -1, ""}, {3, 3, -1, -1, ""},
    {3, 6, -1, -1, ""}, {6, 1, -1, -1, ""}, {41, -1, -1, -1, ""}, {6, 0, -1, -1, ""}, {41, -1, -1, -1, ""},
    {7, 2, -1, -1, ""}, {41, -1, -1, -1, ""}, {43, 1, -1, -1, ""}, {41, -1, -1, -1, ""}, {7, 0, -1, -1, ""},
    {41, -1, -1, -1, ""},
};

// the log of the script; the items left are deleted afterwards
static std::string Summary()
{
    out.clear();
    for (const Step &step : script)
        Op(step.op, step.a, step.b, step.c, step.s);
    std::string summary = out;
    logging = false;
    std::vector<Container *> roots;
    for (size_t n = 0; n < items.size(); n++)
        if (items[n] != nullptr && items[n]->m_pParent == nullptr && items[n]->m_pOwner == nullptr)
            roots.push_back(items[n]);
    for (Container *root : roots)
        delete root;
    items.clear();
    idx.clear();
    return summary;
}

}
