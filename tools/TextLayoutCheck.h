// apktest: TextRenderer's layout with a made-up font (every metric worked out from the character code), so the
// results depend only on the layout code. The summary matches the one the game's own TextRenderer gives for it.
#pragma once
#include "NamcoWorks/System/Text/TextRenderer.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace TextLayoutCheck {

using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::StringUTF8;

static std::string *g_pOut;

static void Out(const char *format, ...)
{
    char text[512];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    *g_pOut += text;
}

struct TestFont : public NamcoWorks::System::Importers::Font
{
    int h, mb, ls;
    TestFont(int height, int minBase, int letterSpacing) : h(height), mb(minBase), ls(letterSpacing) {}
    int GetFontHeight() override { return h; }
    int GetMinBase() override { return mb; }
    int GetLetterSpacing() override { return ls; }
    unsigned int GetCharacterMetrics(unsigned int c, nwRectT<int> *r) override
    {
        r->left = (int)(c % 3) - 1;
        r->top = -(int)(c % 4);
        r->right = r->left + 4 + (int)(c % 9);
        r->bottom = h - (int)(c % 5);
        return (unsigned int)(r->right - r->left);
    }
    int GetKerningPair(unsigned int a, unsigned int b) override { return (int)((a * 7 + b * 3) % 5) - 2; }
    unsigned int DrawCharacter(unsigned int, int, int, float, float) override { return 0; }
};

static int Feedback(int i, int x, int y, nwRectT<int> *r, void *)
{
    Out("F %d %d %d %d %d %d %d\n", i, x, y, r->left, r->top, r->right, r->bottom);
    return 1;
}

struct Drawer : public TextRenderer::IDrawTextBlocksCl
{
    void DrawRectangle(int i, int x, int y, nwRectT<int> *r, TextRenderer::_EOBJTYPE *b, float, float) override
    {
        Out("O %d %d %d %d %d %d %d %d\n", i, x, y, r->left, r->top, r->right, r->bottom, b ? b->m_eType : -1);
    }
};

static std::vector<unsigned int> Packed(const char *text)
{
    StringUTF8 s(text);
    std::vector<unsigned int> v((size_t)s.Length() + 1, 0);
    for (int i = 0; i < s.Length(); i++)
        v[(size_t)i] = (unsigned int)s.GetBuffer()[i];
    return v;
}

// measuring, cutting to fit, the place of every character, and blocks of text and images
static std::string Summary()
{
    std::string out;
    g_pOut = &out;
    static const char *texts[] = { "HELLO WORLD", "Ms. PAC-MAN 1UP",
        "Chomp a Power Pellet to momentarily turn the ghosts blue, then eat them.", "LINE ONE\nLINE TWO\n\nLINE FOUR",
        "   indented text", "SUPERCALIFRAGILISTICEXPIALIDOCIOUS", "A", "Caf\xc3\xa9 d\xc3\xa9j\xc3\xa0 vu \xe3\x81\x82",
        "zero\xe2\x80\x8bwidth\xe2\x80\x8bspace", "a,b,c-d.e f", "\nstarts with newline" };
    static const int rects[][4] = { { 0, 0, 400, 300 }, { 10, 20, 90, 200 }, { 5, 5, 35, 60 }, { 0, 0, 8, 40 } };
    TestFont fonts[2] = { TestFont(20, 15, 1), TestFont(32, 24, 0) };
    static const float scales[][4] = { { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.5f, 1.5f, 1.0f, 1.0f }, { 0.75f, 0.8f, 1.2f, 1.0f } };
    for (int s = 0; s < 3; s++) {
        TextRenderer renderer(&fonts[s & 1], s == 0 ? 0x7fffffff : 3 - s, scales[s][0], scales[s][1], scales[s][2], scales[s][3]);
        for (int t = 0; t < (int)(sizeof texts / sizeof texts[0]); t++) {
            const char *text = texts[t];
            const int *r = rects[(t + s) % 4];
            nwRectT<int> rect;
            rect.left = r[0]; rect.top = r[1]; rect.right = r[2]; rect.bottom = r[3];
            nwRectT<int> m;
            renderer.GetMetrics(text, &m, 0);
            Out("M %d %d %d %d\n", m.left, m.top, m.right, m.bottom);
            std::vector<unsigned int> packed = Packed(text);
            renderer.GetMetrics(packed.data(), &m, 0);
            Out("U %d %d %d %d\n", m.left, m.top, m.right, m.bottom);
            Out("L %d\n", renderer.GetTextLength(text));
            renderer.GetRestrictedMetrics(text, &rect, &m, 0);
            Out("R %d %d %d %d\n", m.left, m.top, m.right, m.bottom);
            char buffer[256];
            strcpy(buffer, text);
            renderer.ModifyStringToFit(buffer, 30 + 25 * t);
            Out("T %s\n", buffer);
            renderer.DrawStringFeedback(text, rect, 0, Feedback, nullptr, (TextRenderer::_ETRHALLIGN)(t % 3),
                                        (TextRenderer::_ETRVALLIGN)((t + s) % 3));
        }
        static const char *blocks[] = { "HELLO |#16,16,0,0,0| WORLD", "A|#10,30,1,1,0|B C D|#8,8,2,0,1|E F G H I J K" };
        for (int b = 0; b < 2; b++) {
            std::vector<TextRenderer::_EOBJTYPE *> objects;
            std::vector<std::vector<unsigned int> *> codes;
            std::vector<NamcoWorks::System::Importers::ImageData *> images;
            char spec[128];
            strcpy(spec, blocks[b]);
            int n = 0;
            for (char *p = strtok(spec, "|"); p != nullptr; p = strtok(nullptr, "|"), n++) {
                TextRenderer::_EOBJTYPE *object = new TextRenderer::_EOBJTYPE();
                if (p[0] == '#') {
                    int w, h, align, fit, ends;
                    sscanf(p + 1, "%d,%d,%d,%d,%d", &w, &h, &align, &fit, &ends);
                    NamcoWorks::System::Importers::ImageData *image = new NamcoWorks::System::Importers::ImageData();
                    image->m_iWidth.m_iValue = w;
                    image->m_iHeight.m_iValue = h;
                    images.push_back(image);
                    object->m_eType = 1;
                    object->m_pData = image;
                    object->m_iMinBase = align;
                    object->m_bEndsLine = ends;
                    object->m_Image.m_bFitLineHeight = fit;
                    object->m_Image.m_fScaleX = 1.0f;
                    object->m_Image.m_fScaleY = 1.0f;
                } else {
                    std::vector<unsigned int> *v = new std::vector<unsigned int>(Packed(p));
                    codes.push_back(v);
                    object->m_eType = 0;
                    object->m_pData = v->data();
                    object->m_nLength = (int)v->size() - 1;
                    object->m_Text.m_fScaleX = 1.0f;
                    object->m_Text.m_fScaleY = 1.0f;
                    object->m_Text.m_pFont = &fonts[n % 2];
                }
                objects.push_back(object);
            }
            nwRectT<int> rect;
            rect.left = 2; rect.top = 3; rect.right = 50 + 300 * b; rect.bottom = 200;
            Drawer drawer;
            renderer.DrawTextBlocks(objects.data(), (unsigned int)objects.size(), rect, &drawer,
                                    (TextRenderer::_ETRHALLIGN)(b + s) , (TextRenderer::_ETRVALLIGN)s);
            for (TextRenderer::_EOBJTYPE *object : objects) {
                Out("B %u %u\n", object->m_nFirst, object->m_nLast);
                delete object;
            }
            for (std::vector<unsigned int> *v : codes)
                delete v;
            for (NamcoWorks::System::Importers::ImageData *image : images)
                delete image;
        }
    }
    return out;
}

}
