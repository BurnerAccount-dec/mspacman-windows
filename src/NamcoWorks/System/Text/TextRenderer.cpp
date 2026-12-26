#include "NamcoWorks/System/Text/TextRenderer.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include <climits>
#include <cstring>

namespace NamcoWorks { namespace System { namespace Text {

using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using Importers::Font;
using Rendering::Renderer;

int TextRenderer::st_DrawCalls;

// The arm64 float-to-int conversions the game uses: saturating, NaN gives 0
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

static unsigned int ToUInt(float value)
{
    if (value != value || value <= 0.0f)
        return 0;
    if (value >= 4294967296.0f)
        return UINT_MAX;
    return (unsigned int)value;
}

// a character as the game reads it from its text: 8-bit characters unsigned
static unsigned int Code(char c) { return (unsigned char)c; }
static unsigned int Code(unsigned int c) { return c; }

// nwRectT<int>::Scale as the game has it (saturating conversions)
static void ScaleRect(nwRectT<int> &rect, float sx, float sy)
{
    int l = ToInt((float)rect.left * sx);
    int r = ToInt((float)rect.right * sx);
    rect.left = l;
    rect.right = r;
    if (sx < 0.0f) {
        rect.left = r;
        rect.right = l;
    }
    int t = ToInt((float)rect.top * sy);
    int b = ToInt((float)rect.bottom * sy);
    rect.top = t;
    rect.bottom = b;
    if (sy < 0.0f) {
        rect.top = b;
        rect.bottom = t;
    }
}

// the copy _getCharacterInformation makes, which leaves out the word at 0x34
static void CopyMetrics(TextRenderer::_tCharMetrics &to, const TextRenderer::_tCharMetrics &from)
{
    to.m_Rect = from.m_Rect;
    to.m_iFontHeight = from.m_iFontHeight;
    to.m_iMinBase = from.m_iMinBase;
    to.m_iLetterSpacing = from.m_iLetterSpacing;
    to.m_bCharacter = from.m_bCharacter;
    to.m_bNewLine = from.m_bNewLine;
    to.m_iImageAlign = from.m_iImageAlign;
    to.m_bFitLineHeight = from.m_bFitLineHeight;
    to.m_fImageScaleX = from.m_fImageScaleX;
    to.m_fImageScaleY = from.m_fImageScaleY;
    to.m_nKernGroup = from.m_nKernGroup;
    to.m_iPad3c = from.m_iPad3c;
    to.m_pKernFont = from.m_pKernFont;
    to.m_fKernScaleX = from.m_fKernScaleX;
    to.m_fKernScaleY = from.m_fKernScaleY;
    to.m_nCode = from.m_nCode;
    to.m_iPad54 = from.m_iPad54;
    to.m_pFont = from.m_pFont;
}

static void ClearMetricsRect(TextRenderer::_tCharMetrics &metrics)
{
    metrics.m_Rect.left = metrics.m_Rect.top = metrics.m_Rect.right = metrics.m_Rect.bottom = 0;
}

// a context as each layout function sets one up: zeroed, then the renderer's scale and flags
static void InitContext(TextRenderer::_tGetCharInfoCtxt &context, const TextRenderer *renderer)
{
    memset((void *)&context, 0, sizeof(context));
    context.m_fScaleX = renderer->m_fScaleX;
    context.m_fScaleY = renderer->m_fScaleY;
    context.m_iFlags = renderer->m_iFlags;
}

TextRenderer::_EOBJTYPE::_EOBJTYPE()
{
    memset((void *)this, 0, sizeof(*this));
}

// ---- IStrTypedBuffer ----

// 0x2b8f68: from the place on, past every space (-1 for a negative place)
int TextRenderer::IStrTypedBuffer::GetFirstCharToBegin(int index)
{
    if (index < 0)
        return -1;
    while (IsLB((unsigned int)index) == 1)
        index++;
    return index;
}

// 0x3101ac: 1 a space or zero width space (the line can break there), 2 a comma, hyphen or full stop, 0 anything else
int TextRenderer::IStrTypedBuffer::IsLBCode(unsigned int code)
{
    if (code == 0xe2808b || code == 0x20)
        return 1;
    return code - 0x2c < 3 ? 2 : 0;
}

// 0x3101e0: 2 at the end of the text
int TextRenderer::IStrTypedBuffer::IsLB(unsigned int index)
{
    if (EndOfStream(index))
        return 2;
    return IsLBCode(GetCodeAt(index));
}

// 0x3102a8: the font's height, minimum base and letter spacing, asked for again only when the font changes
void TextRenderer::IStrTypedBuffer::GetCharacteristics(Font *font, unsigned int &fontHeight, int &minBase, int &letterSpacing)
{
    if (m_pFont != font) {
        m_pFont = font;
        m_iFontHeight = font->GetFontHeight();
        m_iMinBase = font->GetMinBase();
        m_iLetterSpacing = font->GetLetterSpacing();
    }
    fontHeight = (unsigned int)m_iFontHeight;
    minBase = m_iMinBase;
    letterSpacing = m_iLetterSpacing;
}

// 0x310360
void TextRenderer::IStrTypedBuffer::GetMetricsByCharacterCode(unsigned int code, Font *font, _tCharMetrics *metrics)
{
    font->GetCharacterMetrics(code, &metrics->m_Rect);
    GetCharacteristics(font, *(unsigned int *)&metrics->m_iFontHeight, metrics->m_iMinBase, metrics->m_iLetterSpacing);
    metrics->m_bCharacter = 1;
    metrics->m_bNewLine = code == 10;
    _CharMetrics_SetKePInfo(metrics, 0, font, code, 1.0f, 1.0f);
    metrics->m_pFont = font;
}

// ---- CCharTypedBuffer ----

// 0x310408
void TextRenderer::CCharTypedBuffer::GetMetrics(unsigned int index, _tCharMetrics *metrics)
{
    GetMetricsByCharacterCode(((const unsigned char *)m_pText)[index], m_Props.m_pFont, metrics);
}

// 0x2b32bc
unsigned int TextRenderer::CCharTypedBuffer::GetCodeAt(unsigned int index)
{
    return ((const unsigned char *)m_pText)[index];
}

// 0x2b901c
void TextRenderer::CCharTypedBuffer::GetPropsAt(unsigned int, _tObjProps *props)
{
    props->m_eType = 0;
    props->m_pData = &m_Props;
    props->m_bColored = m_bColored;
}

// 0x2b8ff8: the last character counts as the end
bool TextRenderer::CCharTypedBuffer::EndOfStream(unsigned int index)
{
    const char *text = (const char *)m_pText;
    if (text[index] == '\0')
        return true;
    return text[index + 1] == '\0';
}

// 0x2b9460
TextRenderer::CCharTypedBuffer::~CCharTypedBuffer()
{
}

// ---- CUtf8CodeTypedBuffer ----

// 0x3103f4
void TextRenderer::CUtf8CodeTypedBuffer::GetMetrics(unsigned int index, _tCharMetrics *metrics)
{
    GetMetricsByCharacterCode(((const unsigned int *)m_pText)[index], m_Props.m_pFont, metrics);
}

// 0x2b32cc
unsigned int TextRenderer::CUtf8CodeTypedBuffer::GetCodeAt(unsigned int index)
{
    return ((const unsigned int *)m_pText)[index];
}

// 0x2b9034
void TextRenderer::CUtf8CodeTypedBuffer::GetPropsAt(unsigned int, _tObjProps *props)
{
    props->m_eType = 0;
    props->m_pData = &m_Props;
    props->m_bColored = m_bColored;
}

// 0x2b904c
bool TextRenderer::CUtf8CodeTypedBuffer::EndOfStream(unsigned int index)
{
    const unsigned int *text = (const unsigned int *)m_pText;
    if (text[index] == 0)
        return true;
    return text[index + 1] == 0;
}

// 0x2b9464
TextRenderer::CUtf8CodeTypedBuffer::~CUtf8CodeTypedBuffer()
{
}

// ---- CSubtextArrayTypedBuffer ----

// 0x3106bc: numbers the blocks' places one after the other; a text block takes its length and one more, an image one
TextRenderer::CSubtextArrayTypedBuffer::CSubtextArrayTypedBuffer(_EOBJTYPE *const *blocks, unsigned int count)
{
    m_pFont = nullptr;
    m_pText = (void *)blocks;
    m_nBlocks = count;
    unsigned int place = 0;
    for (int i = 0; i < (int)count; i++) {
        _EOBJTYPE *block = blocks[i];
        if (block->m_eType == 0) {
            block->m_nFirst = place;
            block->m_nLast = place + block->m_nLength;
            block->m_iMinBase = block->m_Text.m_pFont->GetMinBase();
            place = block->m_nLast + 1;
        } else if (block->m_eType == 1) {
            block->m_nFirst = place;
            block->m_nLast = place;
            place++;
        }
    }
}

// 0x2b9468
TextRenderer::CSubtextArrayTypedBuffer::~CSubtextArrayTypedBuffer()
{
}

// 0x31041c: the block holding a place, the place within it and the block's number
int TextRenderer::CSubtextArrayTypedBuffer::getCharacterAt(unsigned int index, _EOBJTYPE **block, unsigned int *place,
                                                           unsigned int *number)
{
    _EOBJTYPE *const *blocks = (_EOBJTYPE *const *)m_pText;
    for (unsigned int i = 0; i < m_nBlocks; i++) {
        _EOBJTYPE *b = blocks[i];
        if ((b->m_eType == 0 || b->m_eType == 1) && b->m_nFirst <= index && index <= b->m_nLast) {
            *block = b;
            if (place != nullptr)
                *place = index - b->m_nFirst;
            if (number != nullptr)
                *number = i;
            return 1;
        }
    }
    return 0;
}

// 0x31f3e4: a text block's character, scaled by the block; an image is its own size, on its own
void TextRenderer::CSubtextArrayTypedBuffer::GetMetrics(unsigned int index, _tCharMetrics *metrics)
{
    _EOBJTYPE *block;
    unsigned int place, number;
    if (getCharacterAt(index, &block, &place, &number) == 0)
        return;
    if (block->m_eType == 0) {
        const unsigned int *codes = (const unsigned int *)block->m_pData;
        Font *font = block->m_Text.m_pFont;
        font->GetCharacterMetrics(codes[place], &metrics->m_Rect);
        ScaleRect(metrics->m_Rect, block->m_Text.m_fScaleX, block->m_Text.m_fScaleY);
        metrics->m_iFontHeight = ToInt((float)font->GetFontHeight() * block->m_Text.m_fScaleY);
        metrics->m_iMinBase = ToInt((float)block->m_iMinBase * block->m_Text.m_fScaleY);
        metrics->m_iLetterSpacing = ToInt((float)font->GetLetterSpacing() * block->m_Text.m_fScaleX);
        metrics->m_bCharacter = 1;
        metrics->m_bNewLine = codes[place] == 10;
        _CharMetrics_SetKePInfo(metrics, number, block->m_Text.m_pFont, codes[place], block->m_Text.m_fScaleX,
                                block->m_Text.m_fScaleY);
        metrics->m_pFont = block->m_Text.m_pFont;
    } else if (block->m_eType == 1) {
        metrics->m_bCharacter = 0;
        metrics->m_iImageAlign = block->m_iMinBase;
        metrics->m_bFitLineHeight = block->m_Image.m_bFitLineHeight;
        metrics->m_fImageScaleX = block->m_Image.m_fScaleX;
        metrics->m_fImageScaleY = block->m_Image.m_fScaleY;
        metrics->m_Rect.top = 0;
        metrics->m_Rect.left = 0;
        metrics->m_bNewLine = block->m_bEndsLine == 1;
        Importers::ImageData *image = (Importers::ImageData *)block->m_pData;
        metrics->m_Rect.right = (int)image->m_iWidth;
        int height = (int)image->m_iHeight;
        metrics->m_iLetterSpacing = 0;
        metrics->m_Rect.bottom = height;
    }
}

// 0x310500: -1 for an image, 0 past the end
unsigned int TextRenderer::CSubtextArrayTypedBuffer::GetCodeAt(unsigned int index)
{
    _EOBJTYPE *block;
    unsigned int place;
    if (getCharacterAt(index, &block, &place, nullptr) == 0)
        return 0;
    if (block->m_eType != 0)
        return 0xffffffff;
    return ((const unsigned int *)block->m_pData)[place];
}

// 0x31054c
void TextRenderer::CSubtextArrayTypedBuffer::GetPropsAt(unsigned int index, _tObjProps *props)
{
    _EOBJTYPE *block;
    unsigned int place;
    if (getCharacterAt(index, &block, &place, nullptr) == 0)
        return;
    if (block->m_eType == 0) {
        props->m_eType = 0;
        props->m_pData = &block->m_Text;
        props->m_bColored = 1;
    } else {
        props->m_eType = 1;
        props->m_pImage = (Importers::ImageData *)block->m_pData;
    }
}

// 0x310494: the last place of the last block (an image block's only place)
bool TextRenderer::CSubtextArrayTypedBuffer::EndOfStream(unsigned int index)
{
    _EOBJTYPE *block;
    unsigned int place, number;
    if (getCharacterAt(index, &block, &place, &number) == 0)
        return false;
    if (number + 1 != m_nBlocks)
        return false;
    if (block->m_eType != 0)
        return true;
    return index == block->m_nLast;
}

// 0x3105a8
TextRenderer::_EOBJTYPE *TextRenderer::CSubtextArrayTypedBuffer::GetObjAt(unsigned int index)
{
    _EOBJTYPE *block = nullptr;
    getCharacterAt(index, &block, nullptr, nullptr);
    return block;
}

// 0x310654: an image, or the last place of a text block, is 2
int TextRenderer::CSubtextArrayTypedBuffer::IsLB(unsigned int index)
{
    _EOBJTYPE *block = nullptr;
    getCharacterAt(index, &block, nullptr, nullptr);
    if (block == nullptr || block->m_eType != 0 || block->m_nLast == index)
        return 2;
    return IsLBCode(((const unsigned int *)block->m_pData)[index - block->m_nFirst]);
}

// ---- ILineExtentParser ----

// 0x2b32e0
void TextRenderer::ILineExtentParser::EndStreamToCrtPos(IStrTypedBuffer *, int)
{
}

// 0x2b32e4
void TextRenderer::ILineExtentParser::NewLine(IStrTypedBuffer *, int)
{
}

// 0x2b32e8
void TextRenderer::ILineExtentParser::EndLine(IStrTypedBuffer *, int, int, _tCharMetrics *)
{
}

// 0x2b32ec
int TextRenderer::ILineExtentParser::OpenCharacter(IStrTypedBuffer *, int, int, _tCharMetrics *)
{
    return 0;
}

// 0x2b32f4
int TextRenderer::ILineExtentParser::GetCrtW()
{
    return 0;
}

// 0x2b32fc
void TextRenderer::ILineExtentParser::MarkCrtAsVisited()
{
}

// 0x2b3300
int TextRenderer::ILineExtentParser::BuildCharacterAndGetWidth(IStrTypedBuffer *, int, int, int, _tCharMetrics *,
                                                               _tGetCharInfoCtxt *)
{
    return 0;
}

// 0x2b3308
void TextRenderer::ILineExtentParser::CloseLine()
{
}

// ---- CLineExtentParserGetLineE ----

// 0x318590
TextRenderer::CLineExtentParserGetLineE::CLineExtentParserGetLineE(CharCallback callback, void *user,
                                                                   TextRenderer *renderer, CRMInfoLen *rmInfo,
                                                                   int maxWidth)
{
    m_pfnChar = callback;
    m_pUser = user;
    m_pRenderer = renderer;
    m_iNextStart = 1;
    m_pRMInfo = rmInfo;
    m_iMaxWidth = maxWidth;
    m_Break.m_iIndex = -1;
    m_Visited.m_iIndex = -1;
    m_iUnused0c = 0;
    m_CharRect = nwRectT<int>();
    m_iLastMinBase = 0;
    m_iLastFontHeight = 0;
    // fields the game never sets before using
    m_End.m_iX = m_End.m_iLetterSpacing = m_End.m_iKerning = 0;
    m_Break.m_iX = m_Break.m_iLetterSpacing = m_Break.m_iKerning = 0;
    m_Visited.m_iX = m_Visited.m_iLetterSpacing = m_Visited.m_iKerning = 0;
    m_Prev.m_iX = m_Prev.m_iLetterSpacing = m_Prev.m_iKerning = 0;
    m_Truncate.m_iX = m_Truncate.m_iLetterSpacing = m_Truncate.m_iKerning = 0;
    m_iFirstX = 0;
    resetLine();
    m_Crt.m_iIndex = m_Crt.m_iX = m_Crt.m_iLetterSpacing = m_Crt.m_iKerning = 0;
    m_Prev.m_iIndex = -1;
    m_Prev.m_iX = 0;
    m_End.m_iIndex = -1;
    m_Truncate.m_iIndex = -1;
}

// 0x2b8fd0
TextRenderer::CLineExtentParserGetLineE::~CLineExtentParserGetLineE()
{
}

// 0x318544
void TextRenderer::CLineExtentParserGetLineE::resetLine()
{
    m_iMaxMinBase = 0;
    m_iMaxFontHeight = 0;
    m_iBreakMaxMinBase = 0;
    m_iBreakMaxFontHeight = 0;
    m_iTop = 0;
    m_iBottom = 0;
    m_iBreakBottom = 0;
    m_iBreakTop = 0;
    m_CharRect = nwRectT<int>();
}

// 0x31861c
void TextRenderer::CLineExtentParserGetLineE::NewLine(IStrTypedBuffer *, int)
{
    resetLine();
}

// 0x310244
void TextRenderer::CLineExtentParserGetLineE::recordLastBreak(int index, int x, int letterSpacing, int kerning)
{
    m_Break.m_iIndex = index;
    m_iBreakMaxMinBase = m_iMaxMinBase;
    m_iBreakMaxFontHeight = m_iMaxFontHeight;
    m_iBreakTop = m_iTop;
    m_Break.m_iKerning = kerning;
    m_Break.m_iLetterSpacing = letterSpacing;
    m_Break.m_iX = x;
    m_iBreakBottom = m_iBottom;
}

// 0x31076c
void TextRenderer::CLineExtentParserGetLineE::setE(int index, int x, int letterSpacing, int kerning)
{
    m_End.m_iIndex = index;
    m_End.m_iKerning = kerning;
    m_End.m_iLetterSpacing = letterSpacing;
    m_End.m_iX = x;
}

// 0x310780: the text ends at the current place
void TextRenderer::CLineExtentParserGetLineE::EndStreamToCrtPos(IStrTypedBuffer *, int index)
{
    setE(index, m_Crt.m_iX, m_Crt.m_iLetterSpacing, m_Crt.m_iKerning);
    m_iNextStart = -1;
}

// 0x2b8fbc
void TextRenderer::CLineExtentParserGetLineE::MarkCrtAsVisited()
{
    m_Visited = m_Crt;
}

// 0x2b8fe8
int TextRenderer::CLineExtentParserGetLineE::GetCrtW()
{
    return m_CharRect.right - m_CharRect.left;
}

// 0x310988: the line's tallest character and how far it reaches above and below the baseline
void TextRenderer::CLineExtentParserGetLineE::addCharMetricsToLine(_tCharMetrics *metrics)
{
    int height = metrics->m_iFontHeight;
    int base;
    if (m_iMaxFontHeight == 0) {
        m_iMaxFontHeight = height;
        base = metrics->m_iMinBase;
    } else {
        m_iMaxFontHeight = height < m_iMaxFontHeight ? m_iMaxFontHeight : height;
        base = metrics->m_iMinBase < m_iMaxMinBase ? m_iMaxMinBase : metrics->m_iMinBase;
    }
    m_iMaxMinBase = base;
    int top = -metrics->m_iMinBase;
    m_iTop = top <= m_iTop ? top : m_iTop;
    int bottom = metrics->m_iFontHeight - metrics->m_iMinBase;
    m_iBottom = bottom < m_iBottom ? m_iBottom : bottom;
}

// 0x3184d8: the character's box at x, the font's height tall
void TextRenderer::CLineExtentParserGetLineE::openChar(IStrTypedBuffer *, int, int x, _tCharMetrics *metrics)
{
    int y = 0;
    int width = metrics->m_Rect.right - metrics->m_Rect.left;
    int height = metrics->m_iFontHeight;
    m_CharRect = nwRectT<int>(x, y, width, height);
}

// 0x31ed8c: an image's box at x, scaled down to the line's font height when it fits the line, then placed by its
// alignment (on the baseline, at the bottom, centred or at the top of the line)
void TextRenderer::CLineExtentParserGetLineE::openImg(IStrTypedBuffer *, int, int x, _tCharMetrics *metrics)
{
    if (metrics->m_bFitLineHeight == 1 && m_iLastFontHeight != 0) {
        int zero1 = 0, zero2 = 0;
        int width = (metrics->m_Rect.right - metrics->m_Rect.left) * m_iLastFontHeight /
                    (metrics->m_Rect.bottom - metrics->m_Rect.top);
        m_CharRect = nwRectT<int>(zero1, zero2, width, m_iLastFontHeight);
    } else {
        m_CharRect = metrics->m_Rect;
    }
    ScaleRect(m_CharRect, metrics->m_fImageScaleX, metrics->m_fImageScaleY);
    int dx = x, dy = 0;
    m_CharRect.Offset(dx, dy);
    int height = m_CharRect.bottom - m_CharRect.top;
    int ox = 0, oy;
    switch ((unsigned int)metrics->m_iImageAlign) {
    case 0:
        oy = -m_iLastMinBase;
        break;
    case 1:
        oy = m_iLastFontHeight - m_iLastMinBase - height;
        break;
    case 2:
        oy = m_iLastFontHeight / 2 - m_iLastMinBase - height / 2;
        break;
    case 3:
        oy = -height;
        break;
    default:
        return;
    }
    m_CharRect.Offset(ox, oy);
}

// 0x31eef4: the character's width with its letter spacing and its kerning with the next character of the same group
// (scaled by the context's x scale); its place becomes the current one, and the place before it is kept for "..."
// when the text would no longer fit with them
int TextRenderer::CLineExtentParserGetLineE::BuildCharacterAndGetWidth(IStrTypedBuffer *buffer, int index, int end,
                                                                       int x, _tCharMetrics *metrics,
                                                                       _tGetCharInfoCtxt *context)
{
    int letterSpacing = metrics->m_bCharacter;
    int kerning;
    int width;
    if (metrics->m_bCharacter != 0) {
        letterSpacing = metrics->m_iLetterSpacing;
        openChar(buffer, index, x, metrics);
        kerning = 0;
        width = m_CharRect.right - m_CharRect.left + letterSpacing;
        if (end == 0) {
            _tCharMetrics next;
            ClearMetricsRect(next);
            _getCharacterInformation(buffer, (unsigned int)(index + 1), &next, context);
            if (next.m_bCharacter != 0 && metrics->m_nKernGroup == next.m_nKernGroup) {
                kerning = _GetKerningPair(next.m_pKernFont, metrics->m_nCode, next.m_nCode);
                width = ToInt((float)kerning * context->m_fScaleX) + (m_CharRect.right - m_CharRect.left) + letterSpacing;
            }
        }
    } else {
        openImg(buffer, index, x, metrics);
        width = m_CharRect.right - m_CharRect.left;
        kerning = letterSpacing;
    }
    m_Prev = m_Crt;
    m_Crt.m_iIndex = index;
    m_Crt.m_iLetterSpacing = letterSpacing;
    int crtX = width + m_Crt.m_iX;
    m_Crt.m_iKerning = kerning;
    m_Crt.m_iX = crtX;
    if (index == 0)
        m_iFirstX = crtX;
    if (m_iMaxWidth != 0 && m_pRMInfo->m_pInfo != nullptr && m_Truncate.m_iIndex == -1) {
        if (m_iMaxWidth < m_pRMInfo->m_iDotsWidth + m_pRMInfo->m_pInfo->m_iExtraWidth + crtX)
            m_Truncate = m_Prev;
    }
    return width;
}

// 0x3109f8: a space (or zero width space) is a place the line can break before; a character grows the line, an image
// its height. The character callback is then given it.
int TextRenderer::CLineExtentParserGetLineE::OpenCharacter(IStrTypedBuffer *buffer, int index, int x, _tCharMetrics *metrics)
{
    if (metrics->m_bCharacter != 0) {
        if (metrics->m_nCode == 0x20 || metrics->m_nCode == 0xe2808b)
            recordLastBreak(index - 1, m_Prev.m_iX, m_Prev.m_iLetterSpacing, m_Prev.m_iKerning);
        addCharMetricsToLine(metrics);
        m_iLastFontHeight = metrics->m_iFontHeight;
        m_iLastMinBase = metrics->m_iMinBase;
    } else {
        m_iTop = m_CharRect.top <= m_iTop ? m_CharRect.top : m_iTop;
        m_iBottom = m_CharRect.bottom < m_iBottom ? m_iBottom : m_CharRect.bottom;
        recordLastBreak(index, m_Crt.m_iX, m_Crt.m_iLetterSpacing, m_Crt.m_iKerning);
    }
    if (m_pfnChar == nullptr)
        return 1;
    return (m_pRenderer->*m_pfnChar)(buffer, index, x, 0, &m_CharRect, m_pUser);
}

// 0x3107b4: where the line ends and the next one starts. A new line ends it before itself; otherwise it ends at the
// last break (a space before the character that did not fit, or the character before a comma, hyphen or full stop
// that did not fit), or at the last character visited when it had none.
void TextRenderer::CLineExtentParserGetLineE::EndLine(IStrTypedBuffer *buffer, int index, int end, _tCharMetrics *metrics)
{
    int next;
    if (metrics->m_bCharacter == 0) {
        setE(index, m_Crt.m_iX, m_Crt.m_iLetterSpacing, m_Crt.m_iKerning);
        next = -1;
        if (end == 0)
            next = buffer->GetFirstCharToBegin(m_End.m_iIndex + 1);
        m_iNextStart = next;
        return;
    }
    if (metrics->m_bNewLine != 0) {
        if (index != 0) {
            recordLastBreak(index - 1, m_Prev.m_iX, m_Prev.m_iLetterSpacing, m_Prev.m_iKerning);
            setE(index - 1, m_Prev.m_iX, m_Prev.m_iLetterSpacing, m_Prev.m_iKerning);
            if (end != 0)
                next = -1;
            else
                next = buffer->GetFirstCharToBegin(index + 1);
        } else {
            recordLastBreak(0, m_iFirstX, 0, 0);
            setE(0, m_iFirstX, 0, 0);
            next = buffer->GetFirstCharToBegin(1);
        }
    } else {
        if (buffer->IsLB((unsigned int)index) == 1)
            recordLastBreak(index - 1, m_Prev.m_iX, m_Prev.m_iLetterSpacing, m_Prev.m_iKerning);
        else if (m_Break.m_iIndex == -1)
            recordLastBreak(m_Visited.m_iIndex, m_Visited.m_iX, m_Visited.m_iLetterSpacing, m_Visited.m_iKerning);
        setE(m_Break.m_iIndex, m_Break.m_iX, m_Break.m_iLetterSpacing, m_Break.m_iKerning);
        if (end != 0 && m_End.m_iIndex == index)
            next = -1;
        else if (m_Break.m_iIndex < 0)
            next = 1;
        else
            next = buffer->GetFirstCharToBegin(m_Break.m_iIndex + 1);
    }
    m_iNextStart = next;
    m_iMaxMinBase = m_iBreakMaxMinBase;
    m_iMaxFontHeight = m_iBreakMaxFontHeight;
    m_iTop = m_iBreakTop;
    m_iBottom = m_iBreakBottom;
}

// ---- CLineExtentParserDraw ----

TextRenderer::CLineExtentParserDraw::CLineExtentParserDraw()
    : CLineExtentParserGetLineE(nullptr, nullptr, nullptr, nullptr, 0)
{
}

// 0x2b8fd4
TextRenderer::CLineExtentParserDraw::~CLineExtentParserDraw()
{
}

// 0x31a508: nothing past the line's last character; each character is measured as before, then given to the drawing
// callback with its box moved to the line's place (and onto the baseline)
int TextRenderer::CLineExtentParserDraw::OpenCharacter(IStrTypedBuffer *buffer, int index, int x, _tCharMetrics *metrics)
{
    if (m_iLastIndex < index)
        return 0;
    CLineExtentParserGetLineE::OpenCharacter(buffer, index, x, metrics);
    if (m_pfnDraw == nullptr)
        return 1;
    int top = m_iY - m_iLineTop + m_CharRect.top;
    int width = m_CharRect.right - m_CharRect.left;
    int height = m_CharRect.bottom - m_CharRect.top;
    nwRectT<int> rect(x, top, width, height);
    if (metrics->m_bCharacter != 0) {
        int dx = 0, dy = -metrics->m_iMinBase;
        rect.Offset(dx, dy);
    }
    return (m_pDrawRenderer->*m_pfnDraw)(buffer, index, m_iX, m_iY - m_iLineTop + m_CharRect.top, &rect, m_pDrawUser);
}

// ---- TextRenderer ----

// 0x31013c
TextRenderer::TextRenderer(Font *font, int letterSpacing, float scaleX, float scaleY, float baseScaleX, float baseScaleY)
    : m_Color(Color::BLUE)
{
    m_pFont = font;
    m_iLetterSpacing = letterSpacing;
    m_fScaleX = baseScaleX * scaleX;
    m_fScaleY = baseScaleY * scaleY;
    m_fBaseScaleX = baseScaleX;
    m_fBaseScaleY = baseScaleY;
    m_iFlags = 0;
    m_eFillType = 0;
}

// 0x3101a8
TextRenderer::~TextRenderer()
{
}

// 0x2d7244: the renderer's current colour
void TextRenderer::SetColor(Renderer *renderer)
{
    Color color(renderer->m_Color);
    m_Color = color;
}

// 0x310cd4: plain turns the renderer's raster gradient off
void TextRenderer::SetFillType(_EFILLTYPE type)
{
    m_eFillType = type;
    if (type == FILL_PLAIN && Renderer::m_pKernelModuleInst != nullptr)
        Renderer::m_pKernelModuleInst->SetRasterFillMode((Rendering::RasterFillMode_t)0);
}

// 0x310b8c: a scale making the font that many pixels tall (rounded at half); -1 is 1 to 1
void TextRenderer::SetFontHeight(int height)
{
    if (height == -1) {
        m_fScaleY = 1.0f;
        m_fScaleX = 1.0f;
    } else if (m_pFont != nullptr) {
        float scale = ((float)height + 0.5f) / (float)m_pFont->GetFontHeight();
        m_fScaleY = scale;
        m_fScaleX = scale;
    }
}

// 0x310bfc
int TextRenderer::GetFontHeight() const
{
    if (m_pFont == nullptr)
        return -1;
    return ToInt(m_fScaleY * (float)m_pFont->GetFontHeight());
}

// 0x310270: the font's when 0x7fffffff was given, else the one given
int TextRenderer::GetLetterSpacing() const
{
    if (m_iLetterSpacing == 0x7fffffff)
        return m_pFont->GetLetterSpacing();
    return m_iLetterSpacing;
}

// 0x310c48
void TextRenderer::StartTick()
{
    st_DrawCalls = 0;
}

// 0x310c58
void TextRenderer::EndTick()
{
}

// 0x310b10: bit 0 left, else bit 2 right, else bit 1 centre (left when none); bit 16 top, else bit 18 bottom, else
// bit 17 centre (top when none)
void TextRenderer::graphicsFlagsToAllignment(unsigned int flags, _ETRHALLIGN *hAlign, _ETRVALLIGN *vAlign)
{
    if (flags & 1)
        *hAlign = TRHALLIGN_LEFT;
    else if (flags & 4)
        *hAlign = TRHALLIGN_RIGHT;
    else if (flags & 2)
        *hAlign = TRHALLIGN_CENTER;
    else
        *hAlign = TRHALLIGN_LEFT;
    if (flags & 0x10000)
        *vAlign = TRVALLIGN_TOP;
    else if (flags & 0x40000)
        *vAlign = TRVALLIGN_BOTTOM;
    else if (flags & 0x20000)
        *vAlign = TRVALLIGN_CENTER;
    else
        *vAlign = TRVALLIGN_TOP;
}

// 0x310c5c: the x a line starts at for its alignment; its width leaves out its last letter spacing and kerning
int TextRenderer::getLineCW(_ETRHALLIGN hAlign, const nwRectT<int> &rect, CLineExtentParserGetLineE &line)
{
    if (hAlign == TRHALLIGN_LEFT)
        return 0;
    int width = line.m_End.m_iX - line.m_End.m_iLetterSpacing - line.m_End.m_iKerning;
    if (hAlign == TRHALLIGN_RIGHT)
        return rect.right - rect.left - width;
    if (hAlign == TRHALLIGN_CENTER)
        return (rect.right - rect.left - width) / 2;
    return 0;
}

// 0x310cb4
int TextRenderer::_GetKerningPair(Font *font, unsigned int first, unsigned int second)
{
    return font->GetKerningPair(first, second);
}

// 0x310348
void TextRenderer::_CharMetrics_SetKePInfo(_tCharMetrics *metrics, unsigned int group, Font *font, unsigned int code,
                                           float scaleX, float scaleY)
{
    metrics->m_nKernGroup = group;
    metrics->m_fKernScaleX = scaleX;
    metrics->m_pKernFont = font;
    metrics->m_fKernScaleY = scaleY;
    metrics->m_nCode = code;
}

// 0x31ebb0: a place's metrics, scaled by the context (the height unsigned), from the last 4 places asked for when it
// is one of them
void TextRenderer::_getCharacterInformation(IStrTypedBuffer *buffer, unsigned int index, _tCharMetrics *metrics,
                                            _tGetCharInfoCtxt *context)
{
    for (unsigned int i = 0; i < context->m_nCount; i++) {
        if (context->m_Entries[i].m_nIndex == index) {
            CopyMetrics(*metrics, context->m_Entries[i].m_Metrics);
            return;
        }
    }
    buffer->GetMetrics(index, metrics);
    ScaleRect(metrics->m_Rect, context->m_fScaleX, context->m_fScaleY);
    metrics->m_iFontHeight = ToInt((float)(unsigned int)metrics->m_iFontHeight * context->m_fScaleY);
    metrics->m_iMinBase = ToInt((float)metrics->m_iMinBase * context->m_fScaleY);
    metrics->m_iLetterSpacing = ToInt((float)metrics->m_iLetterSpacing * context->m_fScaleX);
    _tGetCharInfoCtxt::Entry &entry = context->m_Entries[context->m_nNext];
    entry.m_nIndex = index;
    CopyMetrics(entry.m_Metrics, *metrics);
    context->m_nNext = (context->m_nNext + 1) & 3;
    if (context->m_nCount != 4)
        context->m_nCount++;
}

// 0x31a498
void TextRenderer::setGradientOnRect(nwRectT<int> rect)
{
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    if (renderer == nullptr)
        return;
    renderer->SetRasterFillMode((Rendering::RasterFillMode_t)1);
    renderer->SetRasterGradientColors(m_GradientColors[0], m_GradientColors[1], m_GradientColors[2], m_GradientColors[3]);
    renderer->SetRasterGradientRect(rect);
}

// 0x31f630: one line from the place given, as wide as fits: each character is measured and opened until a new line,
// the end of the text, or one that does not fit (the first always fits)
template <class P>
int TextRenderer::enumLineExtent(IStrTypedBuffer *buffer, int width, int first, P *parser)
{
    _tCharMetrics metrics;
    ClearMetricsRect(metrics);
    _tGetCharInfoCtxt context;
    InitContext(context, this);
    parser->NewLine(buffer, first);
    int index = first;
    int x = 0;
    while (true) {
        int end = buffer->EndOfStream((unsigned int)index) ? 1 : 0;
        _getCharacterInformation(buffer, (unsigned int)index, &metrics, &context);
        int charWidth = parser->BuildCharacterAndGetWidth(buffer, index, end, x, &metrics, &context);
        if (metrics.m_bNewLine != 0) {
            parser->MarkCrtAsVisited();
            if (first != index) {
                parser->EndLine(buffer, index, end, &metrics);
                return 1;
            }
            parser->EndLine(buffer, first, end, &metrics);
            return parser->OpenCharacter(buffer, first, x, &metrics);
        }
        int next = x + charWidth;
        if (width < next) {
            if (first != index) {
                parser->EndLine(buffer, index, end, &metrics);
                return 1;
            }
            parser->MarkCrtAsVisited();
            parser->EndLine(buffer, first, end, &metrics);
            return parser->OpenCharacter(buffer, first, x, &metrics);
        }
        parser->MarkCrtAsVisited();
        if (parser->OpenCharacter(buffer, index, x, &metrics) == 0)
            return 0;
        if (end != 0) {
            parser->EndStreamToCrtPos(buffer, index);
            return 1;
        }
        index++;
        x = next;
    }
}

// 0x31f878: the height of all the lines at this width
int TextRenderer::drawPlainString_ComputeHeight(IStrTypedBuffer *buffer, int width)
{
    int height = 0;
    int first = buffer->GetFirstCharToBegin(0);
    while (true) {
        CLineExtentParserGetLineE line(nullptr, nullptr, this, nullptr, 0);
        if (enumLineExtent(buffer, width, first, &line) == 0 || line.m_iUnused0c != 0)
            break;
        first = line.m_iNextStart;
        height += line.m_iBottom - line.m_iTop;
        if (first == -1)
            break;
    }
    return height;
}

// 0x31f07c: the line from first to last, measured again with each character given to the drawing callback, then the
// whole line to the line callback
bool TextRenderer::drawPlainString_SecondStage(CharCallback drawChar, LineCallback drawLine, void *user, int top,
                                               int bottom, int x, int y, int lineY, IStrTypedBuffer *buffer,
                                               const nwRectT<int> &rect, int first, int last, int width)
{
    if (drawChar != nullptr) {
        CLineExtentParserDraw line;
        line.m_iX = x;
        line.m_pfnDraw = drawChar;
        line.m_pDrawUser = user;
        line.m_iLastIndex = last;
        line.m_pDrawRenderer = this;
        line.m_iLineTop = top;
        line.m_iLineBottom = bottom;
        line.m_iY = y + lineY;
        enumLineExtent(buffer, rect.right - rect.left, first, &line);
    }
    if (drawLine == nullptr)
        return true;
    int lineTop = y + lineY;
    int right = width + x;
    int height = bottom - top;
    nwRectT<int> lineRect(x, lineTop, right, height);
    return (this->*drawLine)(buffer, first, last, lineRect, user) != 0;
}

// 0x34399c: the text line by line in the rectangle, aligned (vertically by its whole height). With an _tRMInfo, a
// line that would go below the rectangle with another line of the font after it is cut where "..." still fits,
// "..." is drawn after it and nothing is drawn after that. The gradient fills each line or the whole text.
void TextRenderer::drawPlainString(IStrTypedBuffer *buffer, const nwRectT<int> &rect, int, CharCallback measureChar,
                                   CharCallback drawChar, LineCallback drawLine, void *user, _ETRHALLIGN hAlign,
                                   _ETRVALLIGN vAlign, CRMInfoLen &rmInfo, unsigned int gradient)
{
    int y = 0;
    int width = rect.right - rect.left;
    if (vAlign != TRVALLIGN_TOP || (gradient != 0 && m_eFillType == FILL_GRADIENT_BOX)) {
        int height = drawPlainString_ComputeHeight(buffer, width);
        if (vAlign == TRVALLIGN_BOTTOM) {
            y = rect.bottom - rect.top - height;
        } else if (vAlign == TRVALLIGN_CENTER) {
            y = (rect.bottom - rect.top - height) / 2;
            if (y < 0)
                y = 0;
        }
        if (gradient != 0 && m_eFillType == FILL_GRADIENT_BOX) {
            int left = rect.left, top = rect.top + y;
            nwRectT<int> box(left, top, width, height);
            setGradientOnRect(box);
        }
    }
    int first = buffer->GetFirstCharToBegin(0);
    int lineY = 0;
    while (true) {
        CLineExtentParserGetLineE line(measureChar, user, this, &rmInfo, rect.right - rect.left);
        if (enumLineExtent(buffer, rect.right - rect.left, first, &line) == 0)
            break;
        int x = getLineCW(hAlign, rect, line);
        int nextY = lineY + (line.m_iBottom - line.m_iTop);
        bool cut = false;
        if (rmInfo.m_pInfo != nullptr && rect.bottom - rect.top < y + nextY + rmInfo.m_iFontHeight &&
            0 < line.m_Truncate.m_iIndex && line.m_Truncate.m_iIndex < line.m_End.m_iIndex) {
            cut = true;
            line.m_End = line.m_Truncate;
            rmInfo.m_pInfo->m_iX = line.m_Truncate.m_iX + rmInfo.m_iDotsWidth;
            rmInfo.m_pInfo->m_iY = y + lineY;
        }
        if (gradient != 0 && m_eFillType == FILL_GRADIENT_LINE) {
            int left = 0, top = rect.top + lineY;   // from x 0, not the rectangle's left
            int lineHeight = line.m_iBottom - line.m_iTop;
            nwRectT<int> box(left, top, width, lineHeight);
            setGradientOnRect(box);
        }
        if (cut)
            x = 0;
        if (!drawPlainString_SecondStage(drawChar, drawLine, user, line.m_iTop, line.m_iBottom, x, y, lineY, buffer,
                                         rect, first, line.m_End.m_iIndex,
                                         line.m_End.m_iX - line.m_End.m_iLetterSpacing - line.m_End.m_iKerning))
            break;
        if (cut) {
            int dotsX = line.m_End.m_iX;
            int dotsY = y + line.m_iTop + lineY + m_pFont->GetMinBase();
            DrawStringLite("...", dotsX, dotsY, 0, 0x10001);
            break;
        }
        int next = line.m_iNextStart;
        if (next <= first)
            break;
        first = next;
        lineY = nextY;
    }
    if (gradient != 0 && Renderer::m_pKernelModuleInst != nullptr)
        Renderer::m_pKernelModuleInst->SetRasterFillMode((Rendering::RasterFillMode_t)0);
}

// 0x34492c: an 8-bit text, its lines drawn whole with the renderer's colour; with an _tRMInfo it may end in "..."
void TextRenderer::drawPlainString(const char *text, const nwRectT<int> &rect, int, _ETRHALLIGN hAlign,
                                   _ETRVALLIGN vAlign, _tRMInfo *info)
{
    if (text == nullptr)
        return;
    Color color(m_Color);
    CCharTypedBuffer buffer;
    buffer.m_pText = (void *)text;
    buffer.m_pFont = nullptr;
    buffer.m_Props.m_pFont = m_pFont;
    buffer.m_bColored = 1;
    memcpy(buffer.m_Props.m_Color, &color, 4);
    buffer.m_Props.m_fScaleX = 1.0f;
    buffer.m_Props.m_fScaleY = 1.0f;
    nwRectT<int> box;
    box.Set(rect);
    m_iFlags |= 1;
    CRMInfoLen rmInfo;
    int fontHeight = m_pFont->GetFontHeight();
    rmInfo.m_pInfo = info;
    rmInfo.m_iDotsWidth = 0;
    rmInfo.m_iFontHeight = fontHeight;
    if (info != nullptr) {
        nwRectT<int> dots;
        GetMetrics("...", &dots, 0);
        rmInfo.m_iDotsWidth = ToInt((float)(dots.right - dots.left) * m_fScaleX);
    }
    drawPlainString(&buffer, rect, 0, nullptr, nullptr,
                    &TextRenderer::openLineCBK_drawUtf8Line<CCharTypedBuffer, char>, &box, hAlign, vAlign, rmInfo, 1);
    m_iFlags &= ~1;
}

// 0x344b54: the same with packed UTF-8 characters
void TextRenderer::drawPlainString(StringUTF8 *text, const nwRectT<int> &rect, int, _ETRHALLIGN hAlign,
                                   _ETRVALLIGN vAlign, _tRMInfo *info)
{
    if (text == nullptr)
        return;
    int *chars = text->GetBuffer();
    Color color(m_Color);
    CUtf8CodeTypedBuffer buffer;
    buffer.m_pText = chars;
    buffer.m_pFont = nullptr;
    buffer.m_Props.m_pFont = m_pFont;
    buffer.m_bColored = 1;
    memcpy(buffer.m_Props.m_Color, &color, 4);
    buffer.m_Props.m_fScaleX = 1.0f;
    buffer.m_Props.m_fScaleY = 1.0f;
    nwRectT<int> box;
    box.Set(rect);
    CRMInfoLen rmInfo;
    int fontHeight = m_pFont->GetFontHeight();
    rmInfo.m_pInfo = info;
    rmInfo.m_iDotsWidth = 0;
    rmInfo.m_iFontHeight = fontHeight;
    if (info != nullptr) {
        nwRectT<int> dots;
        GetMetrics("...", &dots, 0);
        rmInfo.m_iDotsWidth = ToInt((float)(dots.right - dots.left) * m_fScaleX);
    }
    m_iFlags |= 1;
    drawPlainString(&buffer, rect, 0, nullptr, nullptr,
                    &TextRenderer::openLineCBK_drawUtf8Line<CUtf8CodeTypedBuffer, unsigned int>, &box, hAlign, vAlign,
                    rmInfo, 1);
    m_iFlags &= ~1;
}

// 0x344abc
void TextRenderer::DrawString(const char *text, const nwRectT<int> &rect, unsigned int flags, _tRMInfo *info)
{
    _ETRHALLIGN hAlign;
    _ETRVALLIGN vAlign;
    graphicsFlagsToAllignment(flags, &hAlign, &vAlign);
    drawPlainString(text, rect, 0, hAlign, vAlign, info);
}

// 0x344b18: the _tRMInfo is not passed on
void TextRenderer::DrawString(const String &text, const nwRectT<int> &rect, unsigned int flags, _tRMInfo *)
{
    DrawString(text.c_str(), rect, flags, nullptr);
}

// 0x344cec: nothing for an empty text
void TextRenderer::DrawString(StringUTF8 *text, const nwRectT<int> &rect, unsigned int flags, _tRMInfo *info)
{
    if (text == nullptr || text->Length() == 0)
        return;
    _ETRHALLIGN hAlign;
    _ETRVALLIGN vAlign;
    graphicsFlagsToAllignment(flags, &hAlign, &vAlign);
    drawPlainString(text, rect, 0, hAlign, vAlign, info);
}

// 0x343938
void TextRenderer::DrawStringLite(const char *text, int x, int y, int noBaseline, unsigned int flags)
{
    drawStringLiteTyped<char>(text, (int)strlen(text), x, y, noBaseline, flags);
}

// 0x344d6c
void TextRenderer::DrawStringLite(const String &text, int x, int y, int noBaseline, unsigned int flags)
{
    DrawStringLite(text.c_str(), x, y, noBaseline, flags);
}

// 0x345728
void TextRenderer::DrawStringLite(unsigned int *text, unsigned int count, int x, int y, int noBaseline, unsigned int flags)
{
    drawStringLiteTyped<unsigned int>(text, (int)count, x, y, noBaseline, flags);
}

// 0x343de0: the text laid out (not drawn), each character given to the callback with its place
void TextRenderer::DrawStringFeedback(const char *text, const nwRectT<int> &rect, int,
                                      int (*feedback)(int, int, int, nwRectT<int> *, void *), void *user,
                                      _ETRHALLIGN hAlign, _ETRVALLIGN vAlign)
{
    if (text == nullptr)
        return;
    Color color(m_Color);
    CCharTypedBuffer buffer;
    buffer.m_pText = (void *)text;
    buffer.m_pFont = nullptr;
    buffer.m_Props.m_pFont = m_pFont;
    buffer.m_bColored = 1;
    memcpy(buffer.m_Props.m_Color, &color, 4);
    struct { int (*fn)(int, int, int, nwRectT<int> *, void *); void *user; } callback = { feedback, user };
    CRMInfoLen rmInfo;
    rmInfo.m_iFontHeight = -1;
    buffer.m_Props.m_fScaleX = 1.0f;
    buffer.m_Props.m_fScaleY = 1.0f;
    rmInfo.m_pInfo = nullptr;
    rmInfo.m_iDotsWidth = 0;
    drawPlainString(&buffer, rect, 0, &TextRenderer::parseTextChars_RenderFeedback, nullptr, nullptr, &callback,
                    hAlign, vAlign, rmInfo, 0);
}

// 0x343f0c
void TextRenderer::DrawStringFeedback(const unsigned int *text, const nwRectT<int> &rect, int,
                                      int (*feedback)(int, int, int, nwRectT<int> *, void *), void *user,
                                      _ETRHALLIGN hAlign, _ETRVALLIGN vAlign)
{
    if (text == nullptr)
        return;
    Color color(m_Color);
    CUtf8CodeTypedBuffer buffer;
    buffer.m_pText = (void *)text;
    buffer.m_pFont = nullptr;
    buffer.m_Props.m_pFont = m_pFont;
    buffer.m_bColored = 1;
    memcpy(buffer.m_Props.m_Color, &color, 4);
    struct { int (*fn)(int, int, int, nwRectT<int> *, void *); void *user; } callback = { feedback, user };
    CRMInfoLen rmInfo;
    rmInfo.m_iFontHeight = -1;
    buffer.m_Props.m_fScaleX = 1.0f;
    buffer.m_Props.m_fScaleY = 1.0f;
    rmInfo.m_pInfo = nullptr;
    rmInfo.m_iDotsWidth = 0;
    drawPlainString(&buffer, rect, 0, &TextRenderer::parseTextChars_RenderFeedback, nullptr, nullptr, &callback,
                    hAlign, vAlign, rmInfo, 0);
}

// 0x344268: blocks of text and images, each character or image given to the drawer
void TextRenderer::DrawTextBlocks(_EOBJTYPE *const *blocks, unsigned int count, const nwRectT<int> &rect,
                                  IDrawTextBlocksCl *drawer, _ETRHALLIGN hAlign, _ETRVALLIGN vAlign)
{
    CSubtextArrayTypedBuffer buffer(blocks, count);
    struct { IDrawTextBlocksCl *drawer; nwRectT<int> rect; } user;
    user.rect = rect;
    user.drawer = drawer;
    CRMInfoLen rmInfo;
    rmInfo.m_iFontHeight = -1;
    rmInfo.m_pInfo = nullptr;
    rmInfo.m_iDotsWidth = 0;
    drawPlainString(&buffer, rect, 0, nullptr, &TextRenderer::parseTextChars_RenderObj, nullptr, &user, hAlign, vAlign,
                    rmInfo, 0);
}

// 0x344334: the box of all the lines laid out with no limit
void TextRenderer::getContainerMetrics(nwRectT<int> *metrics, IStrTypedBuffer *buffer)
{
    int zero1 = 0, zero2 = 0, big1 = 0x7fffffff, big2 = 0x7fffffff;
    nwRectT<int> box(zero1, zero2, big1, big2);
    *metrics = nwRectT<int>();
    CRMInfoLen rmInfo;
    rmInfo.m_iFontHeight = -1;
    rmInfo.m_pInfo = nullptr;
    rmInfo.m_iDotsWidth = 0;
    drawPlainString(buffer, box, 0, nullptr, nullptr, &TextRenderer::openLineCBK_addMeasureRect, metrics,
                    TRHALLIGN_LEFT, TRVALLIGN_TOP, rmInfo, 0);
}

// 0x3444f4
void TextRenderer::GetMetrics(const char *text, nwRectT<int> *metrics, int)
{
    if (text == nullptr)
        return;
    Color color(m_Color);
    CCharTypedBuffer buffer;
    buffer.m_pText = (void *)text;
    buffer.m_pFont = nullptr;
    buffer.m_Props.m_pFont = m_pFont;
    buffer.m_bColored = 0;
    memcpy(buffer.m_Props.m_Color, &color, 4);
    buffer.m_Props.m_fScaleX = 1.0f;
    buffer.m_Props.m_fScaleY = 1.0f;
    getContainerMetrics(metrics, &buffer);
}

// 0x344410
void TextRenderer::GetMetrics(const unsigned int *text, nwRectT<int> *metrics, int)
{
    if (text == nullptr)
        return;
    Color color(m_Color);
    CUtf8CodeTypedBuffer buffer;
    buffer.m_pText = (void *)text;
    buffer.m_pFont = nullptr;
    buffer.m_Props.m_pFont = m_pFont;
    buffer.m_bColored = 0;
    memcpy(buffer.m_Props.m_Color, &color, 4);
    buffer.m_Props.m_fScaleX = 1.0f;
    buffer.m_Props.m_fScaleY = 1.0f;
    getContainerMetrics(metrics, &buffer);
}

// 0x344890
void TextRenderer::GetMetrics(const String &text, nwRectT<int> *metrics, int unused)
{
    GetMetrics(text.c_str(), metrics, unused);
}

// 0x3448c8: the width of the text's box
int TextRenderer::GetTextLength(const char *text)
{
    nwRectT<int> metrics;
    GetMetrics(text, &metrics, 0);
    return metrics.right - metrics.left;
}

// 0x3444b8
int TextRenderer::GetTextLength(const unsigned int *text)
{
    nwRectT<int> metrics;
    GetMetrics(text, &metrics, 0);
    return metrics.right - metrics.left;
}

// 0x344904
int TextRenderer::GetTextLength(const String &text)
{
    return GetTextLength(text.c_str());
}

// 0x344154: the box of the characters laid out in a rectangle. Each is put at the line's start and the line's top,
// as the drawing callback is given them, so the box is as wide as the widest character, not the line.
void TextRenderer::GetRestrictedMetrics(const char *text, const nwRectT<int> *box, nwRectT<int> *metrics, int)
{
    if (text == nullptr)
        return;
    Color color(m_Color);
    CCharTypedBuffer buffer;
    buffer.m_pText = (void *)text;
    buffer.m_pFont = nullptr;
    buffer.m_Props.m_pFont = m_pFont;
    buffer.m_bColored = 1;
    memcpy(buffer.m_Props.m_Color, &color, 4);
    CRMInfoLen rmInfo;
    rmInfo.m_iFontHeight = 0;
    buffer.m_Props.m_fScaleX = 1.0f;
    rmInfo.m_iDotsWidth = 0;
    buffer.m_Props.m_fScaleY = 1.0f;
    *metrics = nwRectT<int>();
    rmInfo.m_iFontHeight = -1;
    rmInfo.m_pInfo = nullptr;
    rmInfo.m_iDotsWidth = 0;
    drawPlainString(&buffer, *box, 0, nullptr, &TextRenderer::parseTextChars_GetMetrics, nullptr, metrics,
                    TRHALLIGN_LEFT, TRVALLIGN_TOP, rmInfo, 0);
}

// 0x344038
void TextRenderer::GetRestrictedMetrics(StringUTF8 *text, const nwRectT<int> *box, nwRectT<int> *metrics, int)
{
    if (text == nullptr)
        return;
    int *chars = text->GetBuffer();
    Color color(m_Color);
    CUtf8CodeTypedBuffer buffer;
    buffer.m_pText = chars;
    buffer.m_pFont = nullptr;
    buffer.m_Props.m_pFont = m_pFont;
    buffer.m_bColored = 1;
    memcpy(buffer.m_Props.m_Color, &color, 4);
    CRMInfoLen rmInfo;
    buffer.m_Props.m_fScaleX = 1.0f;
    buffer.m_Props.m_fScaleY = 1.0f;
    *metrics = nwRectT<int>();
    rmInfo.m_iFontHeight = -1;
    rmInfo.m_pInfo = nullptr;
    rmInfo.m_iDotsWidth = 0;
    drawPlainString(&buffer, *box, 0, nullptr, &TextRenderer::parseTextChars_GetMetrics, nullptr, metrics,
                    TRHALLIGN_LEFT, TRVALLIGN_TOP, rmInfo, 0);
}

// 0x3446f0
void TextRenderer::ModifyStringToFit(char *text, int width)
{
    if (text == nullptr)
        return;
    modifyTypedBufferToFit<char>(text, (int)strlen(text), width);
}

// 0x34488c
void TextRenderer::ModifyStringToFit(unsigned int *text, int length, int width)
{
    modifyTypedBufferToFit<unsigned int>(text, length, width);
}

// 0x310b5c
void TextRenderer::execStringLiteTyped_Draw(unsigned int code, int x, int y, void *, const nwRectT<int> &)
{
    m_pFont->DrawCharacter(code, x, y, m_fScaleX, m_fScaleY);
}

// 0x31f56c: grows the box by the character, its right edge set to the character's (not the widest)
void TextRenderer::execStringLiteTyped_AddToBB(unsigned int, int x, int y, void *box, const nwRectT<int> &metrics)
{
    nwRectT<int> *bounds = (nwRectT<int> *)box;
    nwRectT<int> rect;
    rect.Set(metrics);
    ScaleRect(rect, m_fScaleX, m_fScaleY);
    rect.Offset(x, y);
    if (bounds->right == bounds->left) {
        *bounds = rect;
        return;
    }
    bounds->top = bounds->top <= rect.top ? bounds->top : rect.top;
    bounds->right = x + (rect.right - rect.left);
    bounds->bottom = bounds->bottom < rect.bottom ? rect.bottom : bounds->bottom;
}

// 0x343464 (char) / 0x345268 (packed UTF-8): count characters at x, y on one line, with the font's letter spacing
// and kerning scaled by the renderer, the baseline below y unless told not to. Without bit 0 of the flags it is
// centred (bit 1) or right aligned (bit 2) on x by the whole text's length; without bit 16, centred (bit 17) or
// bottom aligned (bit 18) on y. A line gradient is set over its box first.
template <class T>
void TextRenderer::drawStringLiteTyped(const T *text, int count, int x, int y, int noBaseline, unsigned int flags)
{
    if (text == nullptr)
        return;
    int base = 0;
    if (noBaseline == 0)
        base = ToInt((float)m_pFont->GetMinBase() * m_fScaleY);
    if ((flags & 1) == 0) {
        int length = GetTextLength(text);
        if (flags & 2)
            x -= (int)((unsigned int)length >> 1);
        else if (flags & 4)
            x -= length;
    }
    if ((flags & 0x10000) == 0) {
        unsigned int height = ToUInt((float)m_pFont->GetFontHeight() * m_fScaleY);
        if (flags & 0x20000)
            y -= (int)(height >> 1);
        else if (flags & 0x40000)
            y -= (int)height;
    }
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    if (renderer == nullptr)
        return;
    renderer->PushColor();
    renderer->SetColor(m_Color);
    if (m_eFillType == FILL_GRADIENT_LINE) {
        nwRectT<int> box;
        int letterSpacing = m_pFont->GetLetterSpacing();
        int cx = 0;
        int top = y + base;
        for (const T *p = text; (int)(p - text) < count; p++) {
            nwRectT<int> metrics;
            m_pFont->GetCharacterMetrics(Code(*p), &metrics);
            execStringLiteTyped_AddToBB(Code(*p), x + cx, top, &box, metrics);
            if ((int)(p - text) + 1 < count) {
                int advance = metrics.right - metrics.left + letterSpacing;
                advance += _GetKerningPair(m_pFont, Code(p[0]), Code(p[1]));
                cx += ToInt((float)advance * m_fScaleX);
            }
        }
        box.top -= 1;
        box.bottom += 1;
        nwRectT<int> copy;
        copy.Set(box);
        setGradientOnRect(copy);
    }
    int letterSpacing = m_pFont->GetLetterSpacing();
    int cx = 0;
    int top = y + base;
    for (const T *p = text; (int)(p - text) < count; p++) {
        nwRectT<int> metrics;
        m_pFont->GetCharacterMetrics(Code(*p), &metrics);
        execStringLiteTyped_Draw(Code(*p), x + cx, top, nullptr, metrics);
        if ((int)(p - text) + 1 < count) {
            int advance = metrics.right - metrics.left + letterSpacing;
            advance += _GetKerningPair(m_pFont, Code(p[0]), Code(p[1]));
            cx += ToInt((float)advance * m_fScaleX);
        }
    }
    renderer->PopColor();
}

// 0x3437a4 (char) / 0x343128 (packed UTF-8): a whole line in one go, at its place in the rectangle (user) and on its
// baseline. Nothing is drawn while the rectangle is above the clip; once it is below, the text stops.
template <class B, class T>
int TextRenderer::openLineCBK_drawUtf8Line(IStrTypedBuffer *buffer, int first, int last, nwRectT<int> &rect, void *user)
{
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    if (renderer == nullptr)
        return 1;
    nwRectT<int> *box = (nwRectT<int> *)user;
    nwRectT<int> clip;
    clip = renderer->m_Clip;
    int rasterX, rasterY;
    renderer->GetRasterPos(rasterX, rasterY);
    int dx = -rasterX, dy = -rasterY;
    clip.Offset(dx, dy);
    int left = box->left;
    int top = box->top + ToInt((float)m_pFont->GetMinBase() * m_fScaleY);
    rect.Offset(left, top);
    if (box->bottom < clip.top)
        return 1;
    if (clip.bottom <= box->top)
        return 0;
    if (last < first)
        return 1;
    const T *text = (const T *)((B *)buffer)->m_pText;
    if (last == first && text[last] == (T)10)
        return 1;
    int count = last - (text[last] == 0 ? 1 : 0) - first + 1;
    drawStringLiteTyped<T>(text + first, count, rect.left, rect.top, 1, 0x10001);
    return 1;
}

// 0x31ad68: adds the line's box, moved down by twice the font's minimum base
int TextRenderer::openLineCBK_addMeasureRect(IStrTypedBuffer *, int, int, nwRectT<int> &rect, void *user)
{
    nwRectT<int> *metrics = (nwRectT<int> *)user;
    nwRectT<int> box;
    box.Set(rect);
    int dx = 0;
    int dy = ToInt((float)(m_pFont->GetMinBase() << 1) * m_fScaleY);
    box.Offset(dx, dy);
    if (metrics->right == metrics->left && metrics->bottom == metrics->top)
        *metrics = box;
    else
        metrics->Combine(*metrics, box);
    return 1;
}

// 0x34335c: a character at its place in the rectangle (user), in its buffer's colour and scale
int TextRenderer::parseTextChars_Render(IStrTypedBuffer *buffer, int index, int x, int y, nwRectT<int> *, void *user)
{
    _tObjProps props;
    buffer->GetPropsAt((unsigned int)index, &props);
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    if (renderer == nullptr)
        return 1;
    _tTextProps *text = (_tTextProps *)props.m_pData;
    if (props.m_bColored != 0) {
        renderer->PushColor();
        renderer->SetColor(Color(text->m_Color));
    }
    Font *font = text->m_pFont;
    unsigned int code = buffer->GetCodeAt((unsigned int)index);
    nwRectT<int> *box = (nwRectT<int> *)user;
    font->DrawCharacter(code, x + box->left, y + box->top, text->m_fScaleX * m_fScaleX, text->m_fScaleY * m_fScaleY);
    if (props.m_bColored != 0)
        renderer->PopColor();
    return 1;
}

// 0x3105d0
int TextRenderer::parseTextChars_RenderObj(IStrTypedBuffer *buffer, int index, int x, int y, nwRectT<int> *rect, void *user)
{
    _EOBJTYPE *block = ((CSubtextArrayTypedBuffer *)buffer)->GetObjAt((unsigned int)index);
    struct Drawer { IDrawTextBlocksCl *drawer; nwRectT<int> rect; } *drawer = (Drawer *)user;
    drawer->drawer->DrawRectangle(index, x + drawer->rect.left, y + drawer->rect.top, rect, block, m_fScaleX, m_fScaleY);
    return 1;
}

// 0x2b8f38
int TextRenderer::parseTextChars_RenderFeedback(IStrTypedBuffer *, int index, int x, int y, nwRectT<int> *rect, void *user)
{
    struct Feedback { int (*fn)(int, int, int, nwRectT<int> *, void *); void *user; } *feedback = (Feedback *)user;
    return feedback->fn(index, x, y, rect, feedback->user);
}

// 0x31acc0: adds a box at the place given, the character's size
int TextRenderer::parseTextChars_GetMetrics(IStrTypedBuffer *, int, int x, int y, nwRectT<int> *rect, void *user)
{
    nwRectT<int> *metrics = (nwRectT<int> *)user;
    int width = rect->right - rect->left;
    int height = rect->bottom - rect->top;
    nwRectT<int> box(x, y, width, height);
    if (metrics->right == metrics->left && metrics->bottom == metrics->top)
        *metrics = box;
    else
        metrics->Combine(*metrics, box);
    return 1;
}

// 0x2b9264 (char) / 0x2b9290 (packed UTF-8): keeps the last character still followed by room for "..."
template <class T>
int TextRenderer::_openDrawOutline_StrFit(int index, int x, int, nwRectT<int> *rect, void *user)
{
    struct Fit { int width; int dots; void *text; int length; int last; } *fit = (Fit *)user;
    if (x + (rect->right - rect->left) + fit->dots < fit->width)
        fit->last = index;
    return 1;
}

// 0x34459c (char) / 0x34473c (packed UTF-8): cuts a text that does not fit the width, ending it with "..." from the
// last character that still left room for it (no earlier than 3 from the end)
template <class T>
void TextRenderer::modifyTypedBufferToFit(T *text, int length, int width)
{
    if (text == nullptr)
        return;
    nwRectT<int> dots;
    GetMetrics("...", &dots, 0);
    int zero1 = 0, zero2 = 0, big1 = 0x7fffffff, big2 = 0x7fffffff;
    nwRectT<int> box(zero1, zero2, big1, big2);
    struct Fit { int width; int dots; void *text; int length; int last; } fit;
    int dotsWidth = dots.right - dots.left;
    fit.text = nullptr;
    fit.length = 0;
    fit.last = 0;
    fit.dots = dotsWidth + GetLetterSpacing();
    fit.width = width;
    fit.text = text;
    fit.length = length;
    DrawStringFeedback(text, box, 0, &TextRenderer::_openDrawOutline_StrFit<T>, &fit, TRHALLIGN_LEFT, TRVALLIGN_TOP);
    if (fit.last == fit.length)
        return;
    int keep = fit.length - 3;
    int count = 3;
    if (keep < fit.last) {
        if (keep < 0) {
            fit.last = 0;
            count = fit.length;     // a text shorter than "..." becomes as many dots as it had characters
        } else {
            fit.last = keep;
        }
    }
    for (int i = 0; i < count; i++)
        text[fit.last + i] = (T)'.';
    text[fit.last + count] = (T)0;
}

template int TextRenderer::enumLineExtent<TextRenderer::CLineExtentParserGetLineE>(IStrTypedBuffer *, int, int,
                                                                                   CLineExtentParserGetLineE *);
template void TextRenderer::drawStringLiteTyped<char>(const char *, int, int, int, int, unsigned int);
template void TextRenderer::drawStringLiteTyped<unsigned int>(const unsigned int *, int, int, int, int, unsigned int);

} } }
