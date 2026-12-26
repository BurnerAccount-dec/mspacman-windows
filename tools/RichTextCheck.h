// apktest: a scripted run of the rich text widget and its hyperlinks: texts with font, zoom and colour tags, links,
// line breaks, entities, unknown and broken tags and attributes given twice, read into blocks, laid out in the widget
// with each alignment and at several sizes into regions and HyperLink children, and the links pressed, let go and
// followed, on the stand-in desktop and appearance of the layers check. The summary matches the one the game's own
// code gives for the same script. Painting and images are left out (they need a renderer and the resources), and
// the fonts are ones with made-up metrics: the game finds none by name here, so the text is in the widget's defaults.
#pragma once
#include "StandardCheck.h"
#include "NamcoWorks/Grin/Standard/HyperLink.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Importers/Font.h"

namespace RichTextCheck {

using namespace LayersCheck;
using StandardCheck::reg;
using System::Kernel::Root;
typedef System::Text::TextRenderer TR;

// every value from the character code and the font's settings
struct TestFont : System::Importers::Font {
    int h, mb, ls;
    int GetFontHeight() override { return h; }
    int GetMinBase() override { return mb; }
    int GetLetterSpacing() override { return ls; }
    unsigned int GetCharacterMetrics(unsigned int c, nwRectT<int> *r) override
    {
        r->left = (int)(c % 3) - 1; r->top = -(int)(c % 4); r->right = r->left + 4 + (int)(c % 9); r->bottom = h - (int)(c % 5);
        return (unsigned int)(r->right - r->left);
    }
    int GetKerningPair(unsigned int a, unsigned int b) override { return (int)((a * 7 + b * 3) % 5) - 2; }
};
static TestFont *fonts[2];
static int FI(const void *f) { return f == nullptr ? 0 : (f == fonts[0] ? 3 : (f == fonts[1] ? 4 : 2)); }

static std::string LK(void *d) { return d ? ((Standard::RichTextWidget::HyperlinkDescriptor *)d)->m_szAddress : "-"; }
static std::string CS(const void *c) { char b[16]; const unsigned char *k = (const unsigned char *)c; snprintf(b, sizeof b, "%02x%02x%02x%02x", k[0], k[1], k[2], k[3]); return b; }

static void dumprt(int n, Standard::RichTextWidget *w)
{
    std::vector<TR::_EOBJTYPE *> blocks;
    for (int i = 0; i < w->m_Blocks.m_nCount; i++) blocks.push_back(w->m_Blocks[i]);
    auto BI = [&](TR::_EOBJTYPE *p) { if (!p) return -1; for (size_t i = 0; i < blocks.size(); i++) if (blocks[i] == p) return (int)i; return -2; };
    std::string links;
    for (int i = 0; i < w->m_Links.m_nCount; i++) { if (i) links += ","; links += LK(w->m_Links[i]); }
    L("RT %d al=%d,%d cc=%s use=%d crt=%s fl=%d bd=%d,%d,%d,%d cr=%d,%d,%d,%d,%d,%d,%d tp=%08x,%08x,%s,%d def=%08x,%08x,%s,%d links=%s", n, (int)w->m_eHAlign,
      (int)w->m_eVAlign, CS(&w->m_CustomColor).c_str(), w->m_bUseCustomColor, LK(w->m_pCrtLink).c_str(), w->m_Flags & 1, w->m_Bounds.left, w->m_Bounds.top,
      w->m_Bounds.right, w->m_Bounds.bottom, BI(w->m_CrtRegion.m_pBlock), w->m_CrtRegion.m_iFirst, w->m_CrtRegion.m_iLast, w->m_CrtRegion.m_Rect.left,
      w->m_CrtRegion.m_Rect.top, w->m_CrtRegion.m_Rect.right, w->m_CrtRegion.m_Rect.bottom, B(w->m_CrtTextProps.m_fScaleX), B(w->m_CrtTextProps.m_fScaleY),
      CS(w->m_CrtTextProps.m_Color).c_str(), FI(w->m_CrtTextProps.m_pFont), B(w->m_DefTextProps.m_fScaleX), B(w->m_DefTextProps.m_fScaleY),
      CS(w->m_DefTextProps.m_Color).c_str(), FI(w->m_DefTextProps.m_pFont), links.c_str());
    for (size_t i = 0; i < blocks.size(); i++) {
        TR::_EOBJTYPE *b = blocks[i];
        if (!b) { L(" BK %d -", (int)i); continue; }
        char q[4096];
        int k = snprintf(q, sizeof q, " BK %d t=%d len=%d fl=%u,%u mb=%d nl=%d", (int)i, b->m_eType, b->m_nLength, b->m_nFirst, b->m_nLast, b->m_iMinBase, b->m_bEndsLine);
        if (b->m_eType == 0) {
            k += snprintf(q + k, sizeof q - k, " %08x,%08x,%s,%d,%d link=%s ch=", B(b->m_Text.m_fScaleX), B(b->m_Text.m_fScaleY), CS(b->m_Text.m_Color).c_str(),
                          b->m_Text.m_iPad, FI(b->m_Text.m_pFont), LK(((Standard::RichTextWidget::TextObject *)b)->m_pLink).c_str());
            int m = b->m_nLength + 1;
            if (m > 40) m = 40;
            for (int j = 0; j < m; j++) k += snprintf(q + k, sizeof q - k, j ? ",%x" : "%x", ((unsigned *)b->m_pData)[j]);
        } else {
            k += snprintf(q + k, sizeof q - k, " fit=%d %08x,%08x img=%d link=%s", b->m_Image.m_bFitLineHeight, B(b->m_Image.m_fScaleX), B(b->m_Image.m_fScaleY),
                          II(b->m_pData), LK(b->m_Image.m_pLink).c_str());
        }
        L("%s", q);
    }
    for (int i = 0; i < w->m_Regions.m_nCount; i++) {
        Standard::RichTextWidget::_tDrawRegion &r = w->m_Regions[i];
        L(" RG %d b=%d %d,%d %d,%d,%d,%d", i, BI(r.m_pBlock), r.m_iFirst, r.m_iLast, r.m_Rect.left, r.m_Rect.top, r.m_Rect.right, r.m_Rect.bottom);
    }
    L(" HL %d", w->m_HyperLinks.m_nCount);
}

static void dumphl(int n, Standard::HyperLink *w)
{
    L("SH %d pr=%d pend=%d ul=%d as=%d adr=%s sc=%08x,%08x c=%s b=%d font=%d cap=%s lay=%d,%d,%d,%d par=%d vis=%d", n, w->m_bPressed, w->m_bSizePending,
      w->m_bShowUnderline.m_iValue, w->m_bAutoSize.m_iValue, w->m_szAddress ? w->m_szAddress : "-", B(w->m_fScaleX), B(w->m_fScaleY), CS(&w->m_Color).c_str(),
      w->m_b1ec, FI(w->m_pFont), w->m_sCaption.m_sValue.c_str(), w->m_Layout.left, w->m_Layout.top, w->m_Layout.right, w->m_Layout.bottom, I(w->GetParent()),
      w->m_bVisible);
}

// a hyperlink the script makes itself logs its deletion and resizes (the ones the rich text widget makes are not
// in the script's list)
struct XHyperLink : Standard::HyperLink {
    XHyperLink(const char *n) : HyperLink(n) {}
    ~XHyperLink() override { StandardCheck::forget(this); }
    void OnResize() override { L("Z %d", I(this)); HyperLink::OnResize(); }
    void OnParentResized() override { L("Q %d", I(this)); HyperLink::OnParentResized(); }
};

struct XRichText : Standard::RichTextWidget {
    XRichText(const char *n) : RichTextWidget(n) {}
    ~XRichText() override { StandardCheck::forget(this); }
    void OnParentResized() override { L("Q %d", I(this)); RichTextWidget::OnParentResized(); }
};

static void Op(int op, int a, int b, int c, int d, int e, int f, const char *s)
{
    if (a == -3) a = (int)items.size() - 1;
    if (b == -3 && (op == 1 || op == 2)) b = (int)items.size() - 1;
    Widget *A = a >= 0 && a < (int)items.size() ? items[a] : nullptr;
    Standard::RichTextWidget *R = (Standard::RichTextWidget *)A;
    System::Importers::Font *fs[] = {nullptr, nullptr, fonts[0], fonts[1]};
    if (op == 169 && A != nullptr && A->IsKindOf(Standard::RichTextWidget::CD)) {
        if (d >= R->m_HyperLinks.m_nCount) return;
        A = R->m_HyperLinks[d];
    }
    Standard::HyperLink *H = (Standard::HyperLink *)A;
    switch (op) {
    case 140:
        if (b == 7) { L("N %d", reg(new XRichText(s))); break; }
        if (b == 8) { L("N %d", reg(new XHyperLink(s))); break; }
        StandardCheck::Op(op, a, b, c, d, e, f, s);
        break;
    case 145: { System::Events::EventDispatcher *ev = Root::Events(); ev->Update();
        for (System::Events::GenericEvent *g = ev->GetFirstEvent(WidgetEvent::CD); g; g = ev->GetNextEvent(g, WidgetEvent::CD)) {
            long long p2 = (long long)g->m_pParam2; int rel = -9;
            for (size_t i = 0; i < items.size(); i++) if (items[i] && (long long)&items[i]->m_uidName == p2) rel = (int)i;
            if (rel == -9 && p2 == (long long)&((Widget *)g->m_pSender)->m_uidName) rel = -8;     // a hyperlink's own ID
            L("EV %d %lld %d %lld", I(g->m_pSender), (long long)g->m_pParam1, rel, rel == -9 ? p2 : 0LL);
        }
        break; }
    case 160: R->BuildRTObject(s); break;
    case 161:
        if (A->IsKindOf(Standard::RichTextWidget::CD)) {
            dumprt(a, R);
            if (b) for (int i = 0; i < R->m_HyperLinks.m_nCount; i++) dumphl(-10 - i, R->m_HyperLinks[i]);
        } else if (A->IsKindOf(Standard::HyperLink::CD)) {
            dumphl(a, H);
        }
        break;
    case 162: R->SetHAllign((TR::_ETRHALLIGN)b); break;
    case 163: R->SetVAllign((TR::_ETRVALLIGN)b); break;
    case 164: { Color k; unsigned cc = (unsigned)c; memcpy((void *)&k, &cc, 4); R->SetUseCustomColor(b != 0, k); break; }
    case 165:
        switch (b) {
        case 2: R->Standard::RichTextWidget::OnResize(); break;
        case 3: R->rebuildRTDrawInfo(); break;
        case 4: R->flushRenderingInfo(); break;
        case 5: R->delRTInfo(); break;
        case 6: R->recordRectangleAreaToRegions(); break;
        case 7: R->Standard::RichTextWidget::SetFont(fonts[0]); break;
        case 8: L("TP %d", (char *)R->GetCrtTextProperties() == (char *)&R->m_CrtTextProps ? 0x650 : -1); break;
        case 9: { nwRectT<int> r(c, d, e, f); R->addRectangleToRegions(c * 3, R->m_Blocks.m_nCount ? R->m_Blocks[0] : nullptr, &r); break; }
        }
        break;
    case 166: A->m_pFont = fs[b]; break;
    case 168: L("UR %d", R->Standard::RichTextWidget::OnUpdate(b)); break;
    case 169:
        switch (b) {
        case 0: H->Standard::HyperLink::OnCaptionChanged(); break;
        case 2: { TouchOutputEvent ev = StandardCheck::MK(1, 1, 1, 1, c); ev.m_iField8 = 0; ev.m_iFieldA = 0; ev.m_iFieldE = 1; ev.m_iIndex = 0;
                  L("OT %d", H->Standard::HyperLink::OnTouch(&ev)); break; }
        }
        break;
    case 170: R->m_DefTextProps.m_pFont = fs[b]; R->m_CrtTextProps.m_pFont = fs[b]; break;
    default: StandardCheck::Op(op, a, b, c, d, e, f, s); break;
    }
}

static const Step script[] = {
    {0, -1, 0, 0, 0, 0, 0, "Root"}, {58, 0, 1, 0, 0, 0, 0, ""}, {6, 0, 0, 0, 480, 320, 0, ""},
    {140, -1, 7, 0, 0, 0, 0, "Rich"}, {1, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {166, 1, 2, 0, 0, 0, 0, ""}, {170, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {141, 1, 0, 0, 0, 0, 0, ""}, {165, 1, 8, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "<font name=\"f1\">Hello world</font>"}, {161, 1, 1, 0, 0, 0, 0, ""},
    {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 2, 0, 0, 0, 0, ""},
    {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 1, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 0, 0, 0, 0, 0, ""},
    {6, 1, 10, 10, 90, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {164, 1, 1, -2143281136, 0, 0, 0, ""},
    {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "<font name=\"f1\" color=\"FF102030\">Visit <hyperlink address=\"http://www.namco.com\">our site</hyperlink> now, it is a long line that will wrap</font>"},
    {161, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 1, 0, 0, 0, 0, ""}, {169, 1, 2, 0, 0, 0, 0, ""},
    {161, 1, 1, 0, 0, 0, 0, ""}, {169, 1, 2, 1, 0, 0, 0, ""}, {169, 1, 2, 0, 1, 0, 0, ""},
    {169, 1, 2, 1, 1, 0, 0, ""}, {161, 1, 1, 0, 0, 0, 0, ""}, {145, -1, 0, 0, 0, 0, 0, ""},
    {168, 1, 16, 0, 0, 0, 0, ""}, {145, -1, 0, 0, 0, 0, 0, ""}, {169, 1, 0, 0, 0, 0, 0, ""},
    {161, 1, 1, 0, 0, 0, 0, ""}, {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {162, 1, 2, 0, 0, 0, 0, ""}, {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 10, 107, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {164, 1, 1, -2143281136, 0, 0, 0, ""}, {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "<font name=\"f2\" zoom=\"1.5\">A<image name=\"img0\" verticalAlign=\"center\"/>B<image name=\"img1\" scalex=\"0.5\" scaley=\"2\" zoomReference=\"font\" wrapping=\"singleLine\"/>C<image name=\"nope\"/>D<image name=\"img0\" verticalAlign=\"baseline\" foo=\"1\"/></font>"},
    {161, 1, 1, 0, 0, 0, 0, ""}, {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {162, 1, 2, 0, 0, 0, 0, ""}, {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 10, 124, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {164, 1, 1, -2143281136, 0, 0, 0, ""}, {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "Line one\\nLine two\\n\\nLine four <fd/>after"}, {161, 1, 1, 0, 0, 0, 0, ""},
    {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 2, 0, 0, 0, 0, ""},
    {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 1, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 0, 0, 0, 0, 0, ""},
    {6, 1, 10, 10, 141, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {164, 1, 1, -2143281136, 0, 0, 0, ""},
    {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "<font name=\"f1\">Caf\303\251 \303\274 \346\227\245\346\234\254 \343\201\202</font>"},
    {161, 1, 1, 0, 0, 0, 0, ""}, {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {162, 1, 2, 0, 0, 0, 0, ""}, {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 10, 158, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {164, 1, 1, -2143281136, 0, 0, 0, ""}, {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "<font name=\"zz\" zoom=\"3\">no font</font> <font color=\"ff00FF00\" zoom=\"0.75\">green</font> a &amp; b &lt; c"},
    {161, 1, 1, 0, 0, 0, 0, ""}, {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {162, 1, 2, 0, 0, 0, 0, ""}, {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 10, 175, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {164, 1, 1, -2143281136, 0, 0, 0, ""}, {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "<font name=\"f2\">unclosed <b>bold</font> tail"}, {161, 1, 1, 0, 0, 0, 0, ""},
    {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 2, 0, 0, 0, 0, ""},
    {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 1, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 0, 0, 0, 0, 0, ""},
    {6, 1, 10, 10, 192, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {164, 1, 1, -2143281136, 0, 0, 0, ""},
    {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "<hyperlink address=\"a1\">one</hyperlink> <hyperlink>none</hyperlink> <hyperlink address=\"a2\" address=\"a3\">two <font name=\"f2\">big</font> end</hyperlink>"},
    {161, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 1, 0, 0, 0, 0, ""}, {169, 1, 2, 0, 0, 0, 0, ""},
    {161, 1, 1, 0, 0, 0, 0, ""}, {169, 1, 2, 1, 0, 0, 0, ""}, {169, 1, 2, 0, 1, 0, 0, ""},
    {169, 1, 2, 1, 1, 0, 0, ""}, {161, 1, 1, 0, 0, 0, 0, ""}, {145, -1, 0, 0, 0, 0, 0, ""},
    {168, 1, 16, 0, 0, 0, 0, ""}, {145, -1, 0, 0, 0, 0, 0, ""}, {169, 1, 0, 0, 0, 0, 0, ""},
    {161, 1, 1, 0, 0, 0, 0, ""}, {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {162, 1, 2, 0, 0, 0, 0, ""}, {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 10, 209, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {164, 1, 1, -2143281136, 0, 0, 0, ""}, {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, ""}, {161, 1, 1, 0, 0, 0, 0, ""}, {162, 1, 1, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 2, 0, 0, 0, 0, ""}, {163, 1, 2, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {162, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 10, 226, 60, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {164, 1, 1, -2143281136, 0, 0, 0, ""}, {164, 1, 0, -1, 0, 0, 0, ""},
    {6, 1, 10, 10, 200, 120, 0, ""}, {160, 1, 0, 0, 0, 0, 0, "   "}, {161, 1, 1, 0, 0, 0, 0, ""},
    {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 2, 0, 0, 0, 0, ""},
    {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 1, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 0, 0, 0, 0, 0, ""},
    {6, 1, 10, 10, 243, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {164, 1, 1, -2143281136, 0, 0, 0, ""},
    {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "<font name=\"f1\">x</font>"}, {161, 1, 1, 0, 0, 0, 0, ""}, {162, 1, 1, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 2, 0, 0, 0, 0, ""}, {163, 1, 2, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {162, 1, 0, 0, 0, 0, 0, ""}, {163, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 10, 260, 60, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {164, 1, 1, -2143281136, 0, 0, 0, ""}, {164, 1, 0, -1, 0, 0, 0, ""},
    {6, 1, 10, 10, 200, 120, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "plain <unknown attr=\"v\">inner</unknown> <fd>fd text</fd>"},
    {161, 1, 1, 0, 0, 0, 0, ""}, {162, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {162, 1, 2, 0, 0, 0, 0, ""}, {163, 1, 2, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 1, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {162, 1, 0, 0, 0, 0, 0, ""},
    {163, 1, 0, 0, 0, 0, 0, ""}, {6, 1, 10, 10, 277, 60, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {164, 1, 1, -2143281136, 0, 0, 0, ""}, {164, 1, 0, -1, 0, 0, 0, ""}, {6, 1, 10, 10, 200, 120, 0, ""},
    {165, 1, 4, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {165, 1, 3, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {165, 1, 6, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {165, 1, 5, 0, 0, 0, 0, ""}, {161, 1, 0, 0, 0, 0, 0, ""}, {165, 1, 7, 0, 0, 0, 0, ""},
    {161, 1, 0, 0, 0, 0, 0, ""}, {168, 1, 0, 0, 0, 0, 0, ""}, {165, 1, 9, 3, 4, 10, 10, ""},
    {165, 1, 9, 3, 4, 5, 10, ""}, {165, 1, 9, 3, 5, 5, 10, ""}, {161, 1, 0, 0, 0, 0, 0, ""},
    {166, 1, 3, 0, 0, 0, 0, ""}, {170, 1, 3, 0, 0, 0, 0, ""},
    {160, 1, 0, 0, 0, 0, 0, "<font name=\"f1\" color=\"FF102030\">Visit <hyperlink address=\"http://www.namco.com\">our site</hyperlink> now, it is a long line that will wrap</font>"},
    {161, 1, 0, 0, 0, 0, 0, ""}, {166, 1, 2, 0, 0, 0, 0, ""}, {170, 1, 0, 0, 0, 0, 0, ""},
    {140, -1, 8, 0, 0, 0, 0, "Link"}, {161, -3, 0, 0, 0, 0, 0, ""}, {1, -3, 0, 0, 0, 0, 0, ""},
    {169, -3, 0, 0, 0, 0, 0, ""}, {166, -3, 2, 0, 0, 0, 0, ""}, {161, -3, 0, 0, 0, 0, 0, ""},
    {169, -3, 2, 20, 0, 0, 0, ""}, {161, -3, 0, 0, 0, 0, 0, ""}, {169, -3, 2, 21, 0, 0, 0, ""},
    {169, -3, 2, 6, 0, 0, 0, ""}, {169, -3, 2, 0, 0, 0, 0, ""}, {161, -3, 0, 0, 0, 0, 0, ""},
    {169, -3, 2, 1, 0, 0, 0, ""}, {161, -3, 0, 0, 0, 0, 0, ""}, {145, -1, 0, 0, 0, 0, 0, ""},
    {168, 1, 16, 0, 0, 0, 0, ""}, {145, -1, 0, 0, 0, 0, 0, ""}, {141, -3, 0, 0, 0, 0, 0, ""},
    {55, -1, 0, 0, 0, 0, 0, ""}, {54, 0, 0, 0, 0, 0, 0, ""}, {55, -1, 0, 0, 0, 0, 0, ""},
    {145, -1, 0, 0, 0, 0, 0, ""},
};

// on the layers check's stand-ins, with an event dispatcher (and a threads module when there is none) for the run
static std::string Summary()
{
    TestFont first, second;
    first.h = 20; first.mb = 15; first.ls = 1;
    second.h = 32; second.mb = 24; second.ls = 0;
    fonts[0] = &first;
    fonts[1] = &second;
    System::Events::EventDispatcher *events = Root::m_pEventDispatcher;
    Root::m_pEventDispatcher = new System::Events::EventDispatcher();
    NamcoWorksApi::Threads::KrnThreadManager *threads = NamcoWorksApi::Threads::KrnThreadManager::m_pKernelModuleInst;
    NamcoWorksApi::Threads::KrnThreadManager *ownThreads = nullptr;
    if (threads == nullptr)
        ownThreads = new NamcoWorksApi::Threads::KrnThreadManager();
    std::string summary = RunWith(script, sizeof(script) / sizeof(script[0]), Op);
    Root::Events()->Update();
    Root::Events()->Update();
    delete Root::m_pEventDispatcher;
    Root::m_pEventDispatcher = events;
    if (ownThreads != nullptr) {
        delete ownThreads;
        NamcoWorksApi::Threads::KrnThreadManager::m_pKernelModuleInst = threads;
    }
    fonts[0] = fonts[1] = nullptr;
    return summary;
}

}
