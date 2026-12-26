#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "NamcoWorksApi/Types/Unicode.h"
#include "NamcoWorksApi/Split.h"
#include "Platform/Log.h"
#include <climits>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace NamcoWorks { namespace System { namespace Importers {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::nwPointT;
using NamcoWorksApi::Types::Unicode;
using NamcoWorksApi::Streams::Stream;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;
using Resources::ResourceData;
using Resources::ResourceManager;
using Rendering::Renderer;

ClassDesc *Font::CD;
ClassDesc *TrueTypeFace::CD;
ClassDesc *TrueTypeFaceImporter::CD;
ClassDesc *FontTtf::CD;
ClassDesc *FontTtfImporter::CD;
FT_Library TrueTypeFace::m_FT_Lib;
bool TrueTypeFace::m_bLibraryLoaded;
Array<FontTtf *> FontTtf::m_TTF_Fonts;
int FontTtf::m_iDPI = 96;
bool FontTtf::m_bUseFixedDPI;

// The arm64 float-to-int conversion the game uses: saturating, NaN gives 0
static int ToInt(float value)
{
    if (value != value)
        return 0;
    if (value >= 2147483648.0f)
        return INT_MAX;
    if (value <= -2147483648.0f)
        return INT_MIN;
    return (int)value;
}

// 0x2bd334 (no name in the library): meant to round half away from 0, but its fmodf by 0 gives NaN, so it always
// truncates
static float RoundHalfAway(const float &value)
{
    float x = value;
    float fraction = fmodf(x, 0.0f);
    if (fraction >= 0.5f) {
        if (x >= 0.0f)
            return ceilf(x);
        return floorf(x);
    }
    if (!(x < 0.0f))
        return floorf(x);
    return ceilf(x);
}

// 0x2f84b8
const char *StrCaseStr(const char *text, const char *needle)
{
    while (*text != '\0') {
        long i = 0;
        while ((unsigned char)(needle[i] | 0x20) == (unsigned char)(text[i] | 0x20)) {
            i++;
            if (needle[i] == '\0')
                return text;
        }
        text++;
    }
    return nullptr;
}

// 0x2f8450: 1.1 times the height (truncated), lowered while the glyph would fill less than 70% of it
int ExtendedHeight(int height)
{
    if (height == 0)
        return 0;
    float glyph = (float)height;
    float extended = glyph * 1.1f;
    int rowHeight = ToInt(RoundHalfAway(extended));
    while (glyph / (float)rowHeight < 0.7f)
        rowHeight--;
    return rowHeight;
}

// ======================================================================== Font

// 0x3855ec
Font::Font()
{
}

// 0x35f2fc
Font::~Font()
{
}

// 0x385618
void *Font::InstantiateClass()
{
    return new Font();
}

// 0x2b30f8
ClassDesc *Font::GetCD()
{
    return CD;
}

// 0x361120
bool Font::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355290
bool Font::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b82a8
void Font::Load(Stream *, int, int, int)
{
}

// 0x2b82ac
void Font::Load(Stream *)
{
}

// 0x2b82b0
int Font::GetSpaceSize()
{
    return 0;
}

// 0x2b82b8
int Font::GetFontHeight()
{
    return 0;
}

// 0x2b82c0
int Font::GetMinBase()
{
    return 0;
}

// 0x2b82a0: the game returns whatever is in the return register; the port returns 0
unsigned int Font::DrawCharacter(unsigned int, int, int, float, float)
{
    return 0;
}

// 0x2b82c8
int Font::GetLetterSpacing()
{
    return -1;
}

// 0x2b82a4: the game returns whatever is in the return register; the port returns 0
unsigned int Font::GetCharacterMetrics(unsigned int, nwRectT<int> *)
{
    return 0;
}

// 0x2b82d0
int Font::GetKerningPair(unsigned int, unsigned int)
{
    return 0;
}

// 0x2b82d8
void Font::SetSize(int)
{
}

// 0x2b82dc
int Font::GetSize()
{
    return 0;
}

// 0x2b82e4
void Font::SetTextureFiltering(Rendering::TextureFiltering_t)
{
}

// ======================================================================== TrueTypeFace

// 0x385b60
TrueTypeFace::TrueTypeFace()
{
    m_pFileData = nullptr;
    m_nFileSize = 0;
    m_pFace = nullptr;
}

// 0x35f3a4
TrueTypeFace::~TrueTypeFace()
{
    FT_Done_Face(m_pFace);
    if (m_pFileData != nullptr) {
        free(m_pFileData);
        m_pFileData = nullptr;
    }
}

// 0x385b70
void *TrueTypeFace::InstantiateClass()
{
    return new TrueTypeFace();
}

// 0x2b3118
ClassDesc *TrueTypeFace::GetCD()
{
    return CD;
}

// 0x3611d4
bool TrueTypeFace::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355334
bool TrueTypeFace::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2f8500: FreeType is started once
void TrueTypeFace::LoadFreetypeLibrary(const char *)
{
    if (!m_bLibraryLoaded && FT_Init_FreeType(&m_FT_Lib) == 0)
        m_bLibraryLoaded = true;
}

// 0x2f853c
void TrueTypeFace::UnloadFreetypeLibrary()
{
    if (m_bLibraryLoaded && FT_Done_FreeType(m_FT_Lib) == 0)
        m_bLibraryLoaded = false;
}

// 0x35f450
TrueTypeFaceImporter::~TrueTypeFaceImporter()
{
}

// 0x385b10
void *TrueTypeFaceImporter::InstantiateClass()
{
    return new TrueTypeFaceImporter();
}

// 0x2b3138
ClassDesc *TrueTypeFaceImporter::GetCD()
{
    return CD;
}

// 0x36122c
bool TrueTypeFaceImporter::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355384
bool TrueTypeFaceImporter::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2f8558
bool TrueTypeFaceImporter::CanHandleType(const int &type)
{
    return type == 15;
}

// 0x385b98: the whole file is read into memory and opened as a face with its Unicode character map
bool TrueTypeFaceImporter::Import(Stream *stream, ResourceData **data, const IO::FileDescriptor &)
{
    if (stream == nullptr)
        return false;
    if (*data == nullptr)
        *data = new TrueTypeFace();
    bool opened = stream->Open((NamcoWorksApi::Streams::Stream::OpenMode)0);
    if (!opened)
        return false;
    TrueTypeFace *face = (TrueTypeFace *)*data;
    face->MarkAsChanged();
    long long size = (long long)stream->Size();
    face->m_nFileSize = size;
    unsigned char *buffer = (unsigned char *)malloc((size_t)size);
    face->m_pFileData = buffer;
    if (buffer == nullptr) {
        delete face;
        *data = nullptr;
        stream->Close();
        return false;
    }
    stream->ReadBuffer(buffer, (int)size);
    if (FT_New_Memory_Face(TrueTypeFace::m_FT_Lib, face->m_pFileData, (FT_Long)face->m_nFileSize, 0, &face->m_pFace) != 0) {
        delete face;
        *data = nullptr;
        stream->Close();
        return false;
    }
    FT_Select_Charmap(face->m_pFace, FT_ENCODING_UNICODE);
    stream->Close();
    return opened;
}

// ======================================================================== FontTtf: glyphs, rows and pages

// 0x2f857c
FontTtf::_tTrueTypeGlyph::_tTrueTypeGlyph()
{
    m_iHeight = 0;
    m_iWidth = 0;
    m_iBearingY = 0;
    m_iBearingX = 0;
    m_bLoaded = false;
    m_iPage = -1;
    m_pBlock = nullptr;
    m_pFont = nullptr;
    m_pFace = nullptr;
    m_nGlyphIndex = 0;
    m_iAdvance = 0;
}

// 0x2f85dc: the block is deleted with the glyph (the row keeps a pointer to it too)
FontTtf::_tTrueTypeGlyph::~_tTrueTypeGlyph()
{
    if (m_pBlock != nullptr) {
        delete m_pBlock;
        m_pBlock = nullptr;
    }
}

// 0x2f85b4
void FontTtf::_tTrueTypeGlyph::Unload()
{
    if (m_pBlock != nullptr) {
        delete m_pBlock;
        m_pBlock = nullptr;
    }
}

// 0x387c70: rendered by FreeType at the font's size; bold and italic are made by FreeType when the face has neither
// in its style, and the font's load flags are then not used. A glyph with pixels gets a block 2 pixels bigger than
// its bitmap, and is drawn one pixel in from its edges.
void FontTtf::_tTrueTypeGlyph::Preload(unsigned int glyphIndex, FT_Face face, const unsigned int &size, const int &style,
                                       bool render, bool upload, unsigned int loadFlags)
{
    if (m_bLoaded)
        return;
    unsigned int bold;
    if ((face->style_flags & FT_STYLE_FLAG_BOLD) != 0 || StrCaseStr(face->style_name, "Bold") != nullptr)
        bold = 0;
    else
        bold = style & 1;
    unsigned int italic;
    if ((face->style_flags & FT_STYLE_FLAG_ITALIC) != 0 || StrCaseStr(face->style_name, "Italic") != nullptr)
        italic = 0;
    else
        italic = ((unsigned int)style >> 1) & 1;
    unsigned int synthetic = italic | bold;
    unsigned int flags = 0;
    if (synthetic == 0)
        flags = loadFlags | 0x44;   // FT_LOAD_RENDER | FT_LOAD_CROP_BITMAP
    FT_F26Dot6 charSize = (FT_F26Dot6)((unsigned long long)(size & 0x3ffffff) << 6);
    FT_UInt dpi = (FT_UInt)GetDPI();
    FT_Set_Char_Size(face, charSize, charSize, dpi, (FT_UInt)GetDPI());
    if (FT_Load_Glyph(face, glyphIndex, (FT_Int32)flags) != 0)
        return;
    FT_GlyphSlot slot = face->glyph;
    if (italic != 0)
        FT_GlyphSlot_Oblique(slot);
    if (bold != 0)
        FT_GlyphSlot_Embolden(slot);
    if (synthetic != 0)
        FT_Render_Glyph(slot, FT_RENDER_MODE_NORMAL);
    FT_Bitmap bitmap = slot->bitmap;
    m_iBearingX = (int)(slot->metrics.horiBearingX >> 6);
    m_iBearingY = (int)(slot->metrics.horiBearingY >> 6);
    m_iWidth = (int)((slot->metrics.width + 0x3f) >> 6);
    m_iHeight = (int)((slot->metrics.height + 0x3f) >> 6);
    m_iAdvance = (int)((slot->metrics.horiAdvance + 0x3f) >> 6);
    if (bitmap.width == 0 || !render || bitmap.rows == 0) {
        m_pBlock = nullptr;
    } else {
        nwPointT<int> blockSize;
        blockSize.x = bitmap.width + 2;
        blockSize.y = bitmap.rows + 2;
        _tGlyphPage *page = nullptr;
        m_pBlock = m_pFont->GetBlock(blockSize, m_iPage, page);
        m_pBlock->top = m_pBlock->top + 1;
        m_pBlock->left = m_pBlock->left + 1;
        m_pBlock->right = m_pBlock->right - 1;
        m_pBlock->bottom = m_pBlock->bottom - 1;
        WriteGlyphImageData(bitmap, m_pBlock, page, upload);
    }
    m_bLoaded = true;
}

// 0x2f85e0: the bitmap (read with its width as its pitch) goes into the page with the rows flipped, from the block's
// corner to the page's far edges; then the whole page is copied to the image, which is updated in the renderer
void FontTtf::_tTrueTypeGlyph::WriteGlyphImageData(const FT_Bitmap &bitmap, const nwRectT<int> *block, _tGlyphPage *page,
                                                   bool upload)
{
    if (block->right == block->left || block->bottom == block->top)
        return;
    ImageData *image = page->m_pImage;
    for (int y = block->top; y < (int)image->m_iHeight; y++) {
        int top = block->top;
        for (int x = block->left; x < (int)image->m_iWidth; x++) {
            int left = block->left;
            int height = image->m_iHeight;
            int width = image->m_iWidth;
            if (x - left < (int)bitmap.width && y - top < (int)bitmap.rows)
                page->m_pPixels[(long)(x + ((height - 1) - y) * width)] =
                    bitmap.buffer[(long)((x - left) + (int)bitmap.width * (y - top))];
        }
    }
    if (image->m_pPixels != nullptr) {
        delete[] image->m_pPixels;
        image->m_pPixels = nullptr;
    }
    int size = image->m_iDataSize;
    image->m_pPixels = new unsigned char[(long)size];
    size = image->m_iDataSize;
    memcpy(page->m_pImage->m_pPixels, page->m_pPixels, (size_t)(long)size);
    if (upload && Renderer::m_pKernelModuleInst != nullptr)
        Renderer::m_pKernelModuleInst->UpdateTexture(page->m_pImage, false);
    if (m_pFont != nullptr && m_pFont->m_bFilteringChanged)
        page->m_bFilteringDirty = true;
}

// 0x316844
FontTtf::_tGlyphRow::_tGlyphRow()
{
    int zero = 0;
    m_Rect = nwRectT<int>(zero, zero, zero, zero);
    m_iUsed = 0;
}

// 0x3168b0
FontTtf::_tGlyphRow::_tGlyphRow(const int &x, const int &y, const int &width, const int &height)
    : m_Rect(x, y, width, height)
{
    m_iUsed = 0;
}

// 0x366430
FontTtf::_tGlyphRow::~_tGlyphRow()
{
    for (long i = 0; (int)i < m_Blocks.m_nCount; i++) {
        nwRectT<int> *block = m_Blocks[(int)i];
        if (block != nullptr) {
            delete block;
            m_Blocks[(int)i] = nullptr;
        }
    }
    m_Blocks.Clear();
}

// 0x3664a8: the next block from the left. Only the row's own size is checked, not the width left in it.
nwRectT<int> *FontTtf::_tGlyphRow::GetBlock(const nwPointT<int> &size)
{
    nwRectT<int> *block = nullptr;
    if (size.x <= m_Rect.right - m_Rect.left && size.y <= m_Rect.bottom - m_Rect.top) {
        int x = m_Rect.left + m_iUsed;
        int y = m_Rect.top;
        block = new nwRectT<int>(x, y, size.x, size.y);
        m_Blocks.Add(block);
        m_iUsed = m_iUsed + size.x;
    }
    return block;
}

// 0x3165f8
FontTtf::_tGlyphPage::_tGlyphPage()
{
    m_pImage = nullptr;
    m_iWidth = 0;
    m_iFreeHeight = 0;
    m_pPixels = nullptr;
    m_bFilteringDirty = false;
}

// 0x316638
FontTtf::_tGlyphPage::_tGlyphPage(const int &width, const int &height)
{
    m_pImage = nullptr;
    m_iWidth = width;
    m_iFreeHeight = height;
    m_pPixels = nullptr;
    m_bFilteringDirty = false;
}

// 0x3668e4: the rows, then the texture and the image
FontTtf::_tGlyphPage::~_tGlyphPage()
{
    for (long i = 0; (int)i < m_Rows.m_nCount; i++) {
        _tGlyphRow *row = m_Rows[(int)i];
        if (row != nullptr) {
            delete row;
            m_Rows[(int)i] = nullptr;
        }
    }
    m_Rows.Clear();
    if (m_pImage != nullptr) {
        if (Renderer::m_pKernelModuleInst != nullptr)
            Renderer::m_pKernelModuleInst->DestroyTexture(m_pImage);
        if (m_pImage != nullptr) {
            delete m_pImage;
            m_pImage = nullptr;
        }
    }
    if (m_pPixels != nullptr) {
        delete[] m_pPixels;
        m_pPixels = nullptr;
    }
}

// 0x386f6c: an 8-bit alpha image the page's size; its pixels are left as allocated, the page's own are cleared
bool FontTtf::_tGlyphPage::CreatePageTexture()
{
    if (m_pImage != nullptr)
        return false;
    m_pImage = new ImageData();
    m_pImage->m_iWidth = m_iWidth;
    m_pImage->m_iHeight = m_iFreeHeight;
    m_pImage->m_nTextureWidth = m_iWidth;
    m_pImage->m_nTextureHeight = m_iFreeHeight;
    m_pImage->m_iDataSize = m_iWidth * m_iFreeHeight;
    m_pImage->m_iTextureFormat = 0x1401;    // GL_UNSIGNED_BYTE
    m_pImage->m_iInternalFormat = 0x1906;   // GL_ALPHA
    ImageData *image = m_pImage;
    int size = image->m_iDataSize;
    image->m_pPixels = new unsigned char[(long)size];
    size = m_pImage->m_iDataSize;
    m_pPixels = new unsigned char[(long)size];
    for (int y = 0; y < (int)m_pImage->m_iHeight; y++) {
        for (int x = 0; x < (int)m_pImage->m_iWidth; x++) {
            int height = m_pImage->m_iHeight;
            int width = m_pImage->m_iWidth;
            m_pPixels[(long)(x + ((height - 1) - y) * width)] = 0;
        }
    }
    return true;
}

// 0x3669c4: a new row at the top of the free height, the page's width wide
FontTtf::_tGlyphRow *FontTtf::_tGlyphPage::ExtendCache(const nwPointT<int> &size)
{
    if (m_iFreeHeight < size.y)
        return nullptr;
    int x = 0;
    int y = m_iFreeHeight - size.y;
    _tGlyphRow *row = new _tGlyphRow(x, y, m_iWidth, size.y);
    m_Rows.Add(row);
    m_iFreeHeight = m_iFreeHeight - size.y;
    return row;
}

// 0x366ab8: the first row the block's size fits, else a new row
nwRectT<int> *FontTtf::_tGlyphPage::GetBlock(const nwPointT<int> &size)
{
    for (long i = 0; (int)i < m_Rows.m_nCount; i++) {
        nwRectT<int> *block = m_Rows[(int)i]->GetBlock(size);
        if (block != nullptr)
            return block;
    }
    nwPointT<int> rowSize;
    rowSize.y = ExtendedHeight(size.y);
    rowSize.x = size.x;
    _tGlyphRow *row = ExtendCache(rowSize);
    if (row == nullptr)
        return nullptr;
    return row->GetBlock(size);
}

// ======================================================================== FontTtf

// 0x385a84
FontTtf::FontTtf()
{
    m_iSize = 1;
    m_iStyle = 0;
    m_iSpaceSize = 1;
    m_iLetterSpacing = 1;
    m_iMinBase = (int)0x80000001;
    m_iFontHeight = 1;
    m_bFilteringChanged = false;
    m_bFinishedLoadingPartialFont = false;
    m_iLoadFlags = 0;
    m_iTextureFiltering = (Rendering::TextureFiltering_t)0;   // left as allocated by the game; set before it is read
}

// 0x35ef7c: the glyphs (their blocks are left to the rows), the pages, then the faces' pointers. The font stays in
// m_TTF_Fonts.
FontTtf::~FontTtf()
{
    typedef NamcoWorksApi::Types::HashMap<int, _tTrueTypeGlyph *> GlyphMap;
    GlyphMap::RBTree *node = GlyphMap::ParentLastFirst(m_Glyphs.m_pRoot);
    while (node != nullptr) {
        GlyphMap::RBTree *current = node;
        node = GlyphMap::ParentLastNext(node);
        _tTrueTypeGlyph *glyph = current->value;
        glyph->m_pBlock = nullptr;
        delete glyph;
    }
    m_Glyphs.clear();
    for (long i = 0; i < m_Pages.m_nCount; i++) {
        _tGlyphPage *page = m_Pages[(int)i];
        if (page != nullptr) {
            delete page;
            m_Pages[(int)i] = nullptr;
        }
    }
    m_Pages.Clear();
    for (long i = 0; i < m_Faces.m_nCount; i++)
        m_Faces[(int)i] = nullptr;
    m_Faces.Clear();
}

// 0x385c80
void *FontTtf::InstantiateClass()
{
    return new FontTtf();
}

// 0x2b3128
ClassDesc *FontTtf::GetCD()
{
    return CD;
}

// 0x3611fc
bool FontTtf::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35535c
bool FontTtf::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b3270
void FontTtf::Load(Stream *, int, int, int)
{
}

// 0x2b3274
void FontTtf::Load(Stream *)
{
}

// 0x2f8760
int FontTtf::GetSpaceSize()
{
    return m_iSpaceSize;
}

// 0x2f8770
int FontTtf::GetFontHeight()
{
    return m_iFontHeight;
}

// 0x2f8778
int FontTtf::GetMinBase()
{
    return m_iMinBase;
}

// 0x2f8768
int FontTtf::GetLetterSpacing()
{
    return m_iLetterSpacing;
}

// 0x2f8780
int FontTtf::GetSize()
{
    return m_iSize;
}

// 0x2f8788: every page sets the filtering when it is next drawn
void FontTtf::SetTextureFiltering(Rendering::TextureFiltering_t filtering)
{
    m_iTextureFiltering = filtering;
    for (long i = 0; (int)i < m_Pages.m_nCount; i++) {
        _tGlyphPage *page = m_Pages[(int)i];
        if (page != nullptr)
            page->m_bFilteringDirty = true;
    }
    m_bFilteringChanged = true;
}

// 0x408e94: the glyph's block drawn from its page, placed by its bearings (both scaled by the horizontal scale)
unsigned int FontTtf::DrawCharacter(unsigned int character, int x, int y, float scaleX, float scaleY)
{
    if (character == 0)
        return 0;
    unsigned int key = character;
    _tTrueTypeGlyph *glyph = GetGlyphByChar(key, true, true, true);
    if (glyph == nullptr || glyph->m_pBlock == nullptr)
        return 0;
    nwRectT<int> *block = glyph->m_pBlock;
    if (block->right == block->left || block->bottom == block->top)
        return 0;
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    if (renderer == nullptr)
        return 0;
    int unit = 0;
    renderer->SetTexture(unit, m_Pages[glyph->m_iPage]->m_pImage);
    _tGlyphPage *page = m_Pages[glyph->m_iPage];
    if (page->m_bFilteringDirty) {
        page->m_bFilteringDirty = false;
        renderer->SetTextureFiltering(m_iTextureFiltering);
    }
    block = glyph->m_pBlock;
    int width = block->right - block->left;
    int height = block->bottom - block->top;
    renderer->DrawTexi(x + ToInt((float)glyph->m_iBearingX * scaleX), y - ToInt((float)glyph->m_iBearingY * scaleX),
                       ToInt((float)width * scaleX), ToInt((float)height * scaleY), block->left, block->top, width,
                       height, 0, 0);
    return 0;   // the game returns whatever DrawTexi left in the return register
}

// 0x388494: the advance and the height; returns the height (0 without a glyph), as the game's register holds it
unsigned int FontTtf::GetCharacterMetrics(unsigned int character, nwRectT<int> *metrics)
{
    unsigned int key = character;
    *metrics = nwRectT<int>();
    _tTrueTypeGlyph *glyph = GetGlyphByChar(key, true, true, true);
    if (glyph == nullptr)
        return 0;
    metrics->bottom = glyph->m_iHeight;
    metrics->left = 0;
    metrics->top = 0;
    metrics->right = glyph->m_iAdvance;
    return (unsigned int)glyph->m_iHeight;
}

// 0x388388: FreeType's kerning when both glyphs come from one face that has it, and the first has a width; the
// letter spacing otherwise. 0 when either character is 0.
int FontTtf::GetKerningPair(unsigned int first, unsigned int second)
{
    if (second == 0 || first == 0)
        return 0;
    unsigned int firstKey = first;
    unsigned int secondKey = second;
    _tTrueTypeGlyph *firstGlyph = GetGlyphByChar(firstKey, true, true, true);
    _tTrueTypeGlyph *secondGlyph = GetGlyphByChar(secondKey, true, true, true);
    FT_Face face = secondGlyph->m_pFace;
    if (face != firstGlyph->m_pFace || (face->face_flags & FT_FACE_FLAG_KERNING) == 0)
        return m_iLetterSpacing;
    FT_F26Dot6 charSize = (FT_F26Dot6)(m_iSize << 6);
    FT_UInt dpi = (FT_UInt)GetDPI();
    FT_Set_Char_Size(face, charSize, charSize, dpi, (FT_UInt)GetDPI());
    FT_Vector kerning;
    FT_Get_Kerning(face, firstGlyph->m_nGlyphIndex, secondGlyph->m_nGlyphIndex, FT_KERNING_UNFITTED, &kerning);
    if ((face->face_flags & FT_FACE_FLAG_SCALABLE) == 0) {
        if (firstGlyph->m_iWidth == 0)
            return m_iLetterSpacing;
        return (int)kerning.x;
    }
    if (firstGlyph->m_iWidth == 0)
        return m_iLetterSpacing;
    return (int)(((unsigned long long)(long long)kerning.x + 0x3f) >> 6);
}

// 0x388198: the size on the first face; the glyphs are forgotten (their pages are kept) and the metrics worked out
// again. Deleting the glyphs here also deletes their blocks, which their rows still hold.
void FontTtf::SetSize(int size)
{
    FT_F26Dot6 charSize = (FT_F26Dot6)(size << 6);
    TrueTypeFace *first = m_Faces[0];
    m_iSize = size;
    FT_Face face = first->m_pFace;
    FT_UInt dpi = (FT_UInt)GetDPI();
    FT_Set_Char_Size(face, charSize, charSize, dpi, (FT_UInt)GetDPI());
    typedef NamcoWorksApi::Types::HashMap<int, _tTrueTypeGlyph *> GlyphMap;
    GlyphMap::RBTree *node = GlyphMap::ParentLastFirst(m_Glyphs.m_pRoot);
    while (node != nullptr) {
        GlyphMap::RBTree *current = node;
        node = GlyphMap::ParentLastNext(node);
        _tTrueTypeGlyph *glyph = current->value;
        if (glyph != nullptr)
            delete glyph;
    }
    m_Glyphs.clear();
    unsigned int space = 0x20;
    m_iSpaceSize = GetWidthFromChar(space);
    face = first->m_pFace;
    FT_Size_Metrics &metrics = face->size->metrics;
    float height;
    if ((face->face_flags & FT_FACE_FLAG_SCALABLE) == 0) {
        height = (float)(metrics.height >> 6);
    } else {
        long long box = (long long)face->bbox.yMax - (long long)face->bbox.yMin;
        float boxHeight;
        if ((face->face_flags & FT_FACE_FLAG_SFNT) == 0)
            boxHeight = (float)(box >> 16);
        else
            boxHeight = (float)box;
        height = boxHeight * ((float)metrics.y_ppem / (float)face->units_per_EM);
    }
    float ascender = (float)(metrics.ascender >> 6);
    if ((face->face_flags & FT_FACE_FLAG_FIXED_WIDTH) == 0) {
        m_iMinBase = ToInt(ascender);
    } else {
        FT_Long scaled = FT_MulFix((FT_Long)face->ascender, charSize);
        FT_Long extra = FT_DivFix(scaled, (FT_Long)first->m_pFace->units_per_EM);
        float added;
        if (!GetUseFixedDPI())
            added = (float)((extra + 0x3f) >> 6);
        else
            added = (float)(size / 4);
        height = height + added;
        m_iMinBase = ToInt(std::fma(added, 0.5f, ascender));
    }
    m_iFontHeight = ToInt(height);
}

// 0x388164
int FontTtf::GetWidthFromChar(const unsigned int &character)
{
    if (character == 0)
        return 0;
    return GetGlyphByChar(character, true, true, true)->m_iWidth;
}

// 0x388354
int FontTtf::GetHeightFromChar(const unsigned int &character)
{
    if (character == 0)
        return 0;
    return GetGlyphByChar(character, true, true, true)->m_iHeight;
}

// 0x387edc: a character's glyph, made and cached the first time it is asked for, from the first face that has it
// (or the first face's U+FFFD)
FontTtf::_tTrueTypeGlyph *FontTtf::GetGlyphByChar(const unsigned int &character, bool utf8, bool render, bool upload)
{
    int key = (int)character;
    _tTrueTypeGlyph *glyph = nullptr;
    NamcoWorksApi::Types::HashMap<int, _tTrueTypeGlyph *>::RBTree *node = m_Glyphs.find(key);
    if (node != nullptr) {
        glyph = node->value;
        if (m_Glyphs.m_pRoot != nullptr && glyph != nullptr)
            return glyph;
    }
    if (m_bFinishedLoadingPartialFont)
        _nwKrnOutPrintfI("Character not preloaded, will be loaded now: %d", key);
    unsigned int code;
    if (utf8)
        code = Unicode::UTF8ToUTF32(character);
    else
        code = character;
    long face = 0;
    FT_UInt glyphIndex = 0;
    for (; face < m_Faces.m_nCount; face++) {
        glyphIndex = FT_Get_Char_Index(m_Faces[(int)face]->m_pFace, code);
        if (glyphIndex != 0)
            break;
    }
    if (face >= m_Faces.m_nCount) {
        face = 0;
        glyphIndex = FT_Get_Char_Index(m_Faces[0]->m_pFace, 0xfffd);
    }
    glyph = new _tTrueTypeGlyph();
    glyph->m_pFont = this;
    glyph->m_pFace = m_Faces[(int)face]->m_pFace;
    glyph->m_nGlyphIndex = glyphIndex;
    unsigned int size = (unsigned int)m_iSize;
    glyph->Preload(glyphIndex, m_Faces[(int)face]->m_pFace, size, m_iStyle, render, upload, (unsigned int)m_iLoadFlags);
    key = (int)character;
    node = m_Glyphs.find(key);
    if (node != nullptr)
        node->value = glyph;
    else
        m_Glyphs.insert(key, glyph);
    return glyph;
}

// 0x387ae8: the row whose height the block fills best (needing at least 70%), else a new row on the first page with
// room, else a new page
nwRectT<int> *FontTtf::GetBlock(const nwPointT<int> &size, int &page, _tGlyphPage *&glyphPage)
{
    float best = 0.0f;
    _tGlyphRow *found = nullptr;
    for (long i = 0; (int)i < m_Pages.m_nCount; i++) {
        _tGlyphPage *candidate = m_Pages[(int)i];
        for (long r = 0; (int)r < candidate->m_Rows.m_nCount; r++) {
            _tGlyphRow *row = candidate->m_Rows[(int)r];
            int rowHeight = row->m_Rect.bottom - row->m_Rect.top;
            if (size.y <= rowHeight && size.x <= (row->m_Rect.right - row->m_Rect.left) - row->m_iUsed) {
                float fill = (float)size.y / (float)rowHeight;
                if (best < fill) {
                    page = (int)i;
                    best = fill;
                    glyphPage = m_Pages[(int)i];
                    found = row;
                }
            }
        }
    }
    if (found == nullptr || best < 0.7f) {
        nwPointT<int> rowSize;
        rowSize.y = ExtendedHeight(size.y);
        rowSize.x = size.x;
        long i = 0;
        for (; (int)i < m_Pages.m_nCount; i++) {
            found = m_Pages[(int)i]->ExtendCache(rowSize);
            if (found != nullptr)
                break;
        }
        if ((int)i >= m_Pages.m_nCount) {
            page = m_Pages.m_nCount;
            glyphPage = CreateGlyphPage();
            return glyphPage->GetBlock(size);
        }
        page = (int)i;
        glyphPage = m_Pages[(int)i];
    }
    return found->GetBlock(size);
}

// 0x387a54: 512x512
FontTtf::_tGlyphPage *FontTtf::CreateGlyphPage()
{
    int width = 512;
    int height = 512;
    _tGlyphPage *page = new _tGlyphPage(width, height);
    if (!page->CreatePageTexture()) {
        delete page;
        return nullptr;
    }
    if (m_bFilteringChanged)
        page->m_bFilteringDirty = true;
    m_Pages.Add(page);
    return page;
}

// 0x2f87d0
void FontTtf::UpdateTextures()
{
    for (long i = 0; (int)i < m_Pages.m_nCount; i++) {
        _tGlyphPage *page = m_Pages[(int)i];
        if (page != nullptr) {
            if (Renderer::m_pKernelModuleInst != nullptr)
                Renderer::m_pKernelModuleInst->UpdateTexture(page->m_pImage, false);
            m_Pages[(int)i]->m_bFilteringDirty = true;
        }
    }
}

// 0x388510: after the GL context is lost: the pages go without deleting their (lost) textures, and the glyphs are
// made again, in the order of the walk that forgot them
void FontTtf::ReLoadFontOnContexDestroyed()
{
    Array<int> characters;
    typedef NamcoWorksApi::Types::HashMap<int, _tTrueTypeGlyph *> GlyphMap;
    GlyphMap::RBTree *node = GlyphMap::ParentLastFirst(m_Glyphs.m_pRoot);
    while (node != nullptr) {
        GlyphMap::RBTree *current = node;
        node = GlyphMap::ParentLastNext(node);
        _tTrueTypeGlyph *glyph = current->value;
        int key = current->key;
        characters.Add(key);
        glyph->m_pBlock = nullptr;
        delete glyph;
    }
    m_Glyphs.clear();
    for (long i = 0; i < m_Pages.m_nCount; i++) {
        _tGlyphPage *page = m_Pages[(int)i];
        unsigned char *name = page->m_pImage->m_pData;
        if (Renderer::m_pKernelModuleInst != nullptr)
            Renderer::m_pKernelModuleInst->RemoveUpdateTexture(page->m_pImage);
        if (name != nullptr)
            delete[] name;
        page->m_pImage->m_pData = nullptr;
        if (page->m_pImage != nullptr) {
            delete page->m_pImage;
            page->m_pImage = nullptr;
        }
        page = m_Pages[(int)i];
        if (page != nullptr) {
            delete page;
            m_Pages[(int)i] = nullptr;
        }
    }
    m_Pages.Clear();
    for (long i = 0; (int)i < characters.m_nCount; i++) {
        unsigned int character = (unsigned int)characters[(int)i];
        GetGlyphByChar(character, true, true, true);
    }
}

// 0x2f8744
void FontTtf::SetFinishedLoadingPartialFont()
{
    m_bFinishedLoadingPartialFont = true;
}

// 0x2f874c
void FontTtf::SetLoadFlags(int flags)
{
    m_iLoadFlags = flags;
}

// 0x29fcfc: the faces are files in the .fnt's folder; the size is set on the first
void FontTtf::Load(const String &location, String *faces, const int &letterSpacing, const int &size, const int &style)
{
    Array<String> names;
    NamcoWorksApi::Split(*faces, ";", names);
    for (long i = 0; (int)i < names.m_nCount; i++)
        names[(int)i] = location + names[(int)i];
    ResourceManager *manager = ResourceManager::m_pKernelModuleInst;
    if (manager == nullptr)
        return;
    for (long i = 0; i < names.m_nCount; i++) {
        IO::FileType_t type = IO::FILE_TYPE_TTF;
        IO::FileDescriptor file(names[(int)i].c_str(), type);
        Resources::ResourceItem *item = manager->GetResource(file);
        if (item == nullptr) {
            _nwKrnOutPrintfI("Could not load font face %s.", names[(int)i].c_str());
        } else {
            m_iStyle = style;
            m_Faces.Add((TrueTypeFace *)item->m_pData);
        }
    }
    SetSize(size);
    m_iLetterSpacing = letterSpacing;
}

// 0x2f8830 and after
void FontTtf::AddStringToFontLibrary(unsigned int *characters, int count, bool)
{
    for (int i = 0; i < count; i++) {
        for (long f = 0; (int)f < m_TTF_Fonts.m_nCount; f++)
            m_TTF_Fonts[(int)f]->GetGlyphByChar(*characters, true, true, false);
        characters = characters + 1;
    }
}

// 0x2f8804
void FontTtf::SetDPI(int dpi)
{
    m_iDPI = dpi;
}

// 0x2f8814
int FontTtf::GetDPI()
{
    return m_iDPI;
}

// 0x2f8824
void FontTtf::SetUseFixedDPI(bool fixed)
{
    m_bUseFixedDPI = fixed;
}

// 0x2f8834
bool FontTtf::GetUseFixedDPI()
{
    return m_bUseFixedDPI;
}

// ======================================================================== FontTtfImporter

// 0x35f4e0
FontTtfImporter::~FontTtfImporter()
{
}

// 0x385c30
void *FontTtfImporter::InstantiateClass()
{
    return new FontTtfImporter();
}

// 0x2b3148
ClassDesc *FontTtfImporter::GetCD()
{
    return CD;
}

// 0x361254
bool FontTtfImporter::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3553ac
bool FontTtfImporter::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2f8568
bool FontTtfImporter::CanHandleType(const int &type)
{
    return type == 16;
}

// 0x39ff78: line 0 the number of faces, then a file per line, then the style ("Regular", "Bold", "Italic", read
// anywhere in the line), then the size. Reading stops after the size, so the letter spacing below it stays 0. The
// last byte of the file is never read. On an error the font is deleted, and the stream left open.
bool FontTtfImporter::Import(Stream *stream, ResourceData **data, const IO::FileDescriptor &file)
{
    if (stream == nullptr)
        return false;
    if (*data == nullptr)
        *data = new FontTtf();
    bool opened = stream->Open((NamcoWorksApi::Streams::Stream::OpenMode)0);
    if (!opened)
        return false;
    FontTtf *font = (FontTtf *)*data;
    font->MarkAsChanged();
    char *line = new char[(long)stream->Size()];
    String *faces = new String("");
    int size = 0;
    int style = 0;
    int letterSpacing = 0;
    if (stream->Size() < 1) {
        delete[] line;
        delete faces;
        return false;
    }
    int count = 0;
    int number = 0;
    unsigned int last = (unsigned int)(stream->Size() - 1);
    const char *error = nullptr;
    while ((unsigned int)stream->Pos() < last) {
        stream->ReadLineCRLF(line, stream->Size());
        if (number == 0) {
            count = atoi(line);
            if ((count & 0x7fffffff) == 0 || count == 0x7fffffff) {
                error = "Can't parse TTF descriptor: Invalid Font Count!";
                break;
            }
        } else if (number == count + 1) {
            if (StrCaseStr(line, "Regular") != nullptr)
                style = 0;
            if (StrCaseStr(line, "Bold") != nullptr)
                style = style | 1;
            if (StrCaseStr(line, "Italic") != nullptr)
                style = style | 2;
        } else if (number == count + 2) {
            size = atoi(line);
            if ((size & 0x7fffffff) == 0 || size == 0x7fffffff) {
                error = "Can't parse TTF descriptor: Invalid Font Size or Not Enough Fonts!\n";
                break;
            }
            break;
        } else if (number == count + 3) {
            letterSpacing = atoi(line);
            if ((letterSpacing & 0x7fffffff) == 0 || letterSpacing == 0x7fffffff) {
                error = "Can't parse TTF descriptor: Invalid Letter Spacing or Not Enough Fonts!\n";
                break;
            }
            break;
        } else {
            *faces += String(line);
            if (number <= count)
                *faces += String(";");
        }
        number++;
    }
    if (error != nullptr) {
        _nwKrnOutPrintfI(error);
        if (*data != nullptr) {
            delete *data;
            *data = nullptr;
        }
        return false;
    }
    delete[] line;
    font->Load(file.m_sLocation, faces, letterSpacing, size, style);
    FontTtf::m_TTF_Fonts.Add(font);
    delete faces;
    stream->Close();
    return opened;
}

} } }
