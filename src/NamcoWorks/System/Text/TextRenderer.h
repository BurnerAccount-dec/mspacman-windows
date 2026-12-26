// NamcoWorks::System::Text::TextRenderer: lays text out in a rectangle (line breaks at spaces, zero width spaces and
// commas, alignment, "..." where it does not fit) and draws it with a Font. The text comes through a typed buffer:
// 8-bit characters, packed UTF-8 characters (StringUTF8), or blocks of text and images (CSubtextArrayTypedBuffer).
// A line is measured by a CLineExtentParserGetLineE, then drawn by a CLineExtentParserDraw.
#pragma once
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorksApi/Types/Color.h"
#include "NamcoWorksApi/Types/Rect.h"
#include "NamcoWorksApi/Types/String.h"
#include "NamcoWorksApi/Types/StringUTF8.h"

namespace NamcoWorks { namespace System {
namespace Importers { class ImageData; }
namespace Rendering { class Renderer; }
namespace Text {

class TextRenderer
{
public:
    enum _ETRHALLIGN { TRHALLIGN_LEFT = 0, TRHALLIGN_RIGHT = 1, TRHALLIGN_CENTER = 2 };
    enum _ETRVALLIGN { TRVALLIGN_TOP = 0, TRVALLIGN_BOTTOM = 1, TRVALLIGN_CENTER = 2 };
    // 0 plain, 1 a gradient over each line, 2 a gradient over the whole text
    enum _EFILLTYPE { FILL_PLAIN = 0, FILL_GRADIENT_LINE = 1, FILL_GRADIENT_BOX = 2 };

    // how the characters of a buffer are drawn (0x18 bytes)
    struct _tTextProps
    {
        float m_fScaleX;                        // 0x00
        float m_fScaleY;                        // 0x04
        unsigned char m_Color[4];               // 0x08: a Color
        int m_iPad;                             // 0x0c
        Importers::Font *m_pFont;               // 0x10
    };

    // a block of a CSubtextArrayTypedBuffer (0x38 bytes): 0 text, 1 an image
    struct _EOBJTYPE
    {
        int m_eType;                    // 0x00
        int m_nLength;                  // 0x04: text: the last character's place in the block
        unsigned int m_nFirst;          // 0x08: set by the buffer, its first place in the whole text
        unsigned int m_nLast;           // 0x0c
        void *m_pData;                  // 0x10: text: the packed characters; image: its ImageData
        int m_iMinBase;                 // 0x18: text: set by the buffer from the font; image: vertical alignment
        int m_bEndsLine;                // 0x1c: image: 1 ends the line
        union {
            _tTextProps m_Text;         // 0x20
            struct {
                int m_bFitLineHeight;   // 0x20
                float m_fScaleX;        // 0x24
                float m_fScaleY;        // 0x28
                void *m_pLink;          // 0x30: the rich text widget's hyperlink it is in (not read by the renderer)
            } m_Image;
        };

        _EOBJTYPE();    // all zero (the game's are filled in by their owners)
    };

    // what a buffer gives for a character (0x18 bytes)
    struct _tObjProps
    {
        int m_eType;                    // 0x00
        int m_iPad;
        union {
            int m_bColored;             // 0x08: text: the colour is set before drawing
            Importers::ImageData *m_pImage;
        };
        void *m_pData;                  // 0x10: text: its _tTextProps
    };

    // a character's size and the values kept with it (0x60 bytes)
    struct _tCharMetrics
    {
        NamcoWorksApi::Types::nwRectT<int> m_Rect;  // 0x00
        int m_iFontHeight;                          // 0x10
        int m_iMinBase;                             // 0x14
        int m_iLetterSpacing;                       // 0x18
        int m_bCharacter;                           // 0x1c: 0 an image
        int m_bNewLine;                             // 0x20
        int m_iImageAlign;                          // 0x24: 0 on the baseline, 1 bottom, 2 centre, 3 top
        int m_bFitLineHeight;                       // 0x28
        float m_fImageScaleX;                       // 0x2c
        float m_fImageScaleY;                       // 0x30
        int m_iPad34;                               // 0x34: never copied
        unsigned int m_nKernGroup;                  // 0x38: kerning is between characters of one group
        int m_iPad3c;
        Importers::Font *m_pKernFont;               // 0x40
        float m_fKernScaleX;                        // 0x48
        float m_fKernScaleY;                        // 0x4c
        unsigned int m_nCode;                       // 0x50
        int m_iPad54;
        Importers::Font *m_pFont;                   // 0x58
    };

    // the last 4 characters measured, by place (0x1c8 bytes)
    struct _tGetCharInfoCtxt
    {
        struct Entry
        {
            unsigned int m_nIndex;      // 0x00
            int m_iPad;
            _tCharMetrics m_Metrics;    // 0x08
        };
        unsigned int m_nCount;          // 0x000: up to 4
        unsigned int m_nNext;           // 0x004: the slot written next
        Entry m_Entries[4];             // 0x008
        float m_fScaleX;                // 0x1a8
        float m_fScaleY;                // 0x1ac
        int m_iFlags;                   // 0x1b0: the renderer's flags
        unsigned char m_Rest[0x14];     // 0x1b4
    };

    // where "..." went when a text was cut short (the caller's)
    struct _tRMInfo
    {
        int m_iExtraWidth;  // 0x0: room to keep after the "..."
        int m_iX;           // 0x4: set: the end of the text kept
        int m_iY;           // 0x8: set: the top of its line
    };

    struct CRMInfoLen
    {
        _tRMInfo *m_pInfo;  // 0x0
        int m_iDotsWidth;   // 0x8: of "...", scaled
        int m_iFontHeight;  // 0xc
    };

    // a place in the text with its x, letter spacing and kerning (16 bytes)
    struct _tCrt
    {
        int m_iIndex;
        int m_iX;
        int m_iLetterSpacing;
        int m_iKerning;
    };

    class IStrTypedBuffer
    {
    public:
        int m_iFontHeight;          // 0x08: of m_pFont
        int m_iMinBase;             // 0x0c
        int m_iLetterSpacing;       // 0x10
        Importers::Font *m_pFont;   // 0x18: the font the values above are for
        void *m_pText;              // 0x20

        virtual void GetMetrics(unsigned int index, _tCharMetrics *metrics) = 0;       // 0x00
        virtual unsigned int GetCodeAt(unsigned int index) = 0;                         // 0x08
        virtual void GetPropsAt(unsigned int index, _tObjProps *props) = 0;            // 0x10
        virtual bool EndOfStream(unsigned int index) = 0;                              // 0x18
        virtual int GetFirstCharToBegin(int index);                                    // 0x20
        virtual int IsLB(unsigned int index);                                          // 0x28
        virtual ~IStrTypedBuffer() {}                                                   // 0x30

        int IsLBCode(unsigned int code);
        void GetCharacteristics(Importers::Font *font, unsigned int &fontHeight, int &minBase, int &letterSpacing);
        void GetMetricsByCharacterCode(unsigned int code, Importers::Font *font, _tCharMetrics *metrics);
    };

    // a zero-terminated 8-bit text (0x48 bytes)
    class CCharTypedBuffer : public IStrTypedBuffer
    {
    public:
        _tTextProps m_Props;    // 0x28
        int m_bColored;         // 0x40

        void GetMetrics(unsigned int index, _tCharMetrics *metrics) override;
        unsigned int GetCodeAt(unsigned int index) override;
        void GetPropsAt(unsigned int index, _tObjProps *props) override;
        bool EndOfStream(unsigned int index) override;
        ~CCharTypedBuffer() override;
    };

    // packed UTF-8 characters, ending with 0 (0x48 bytes)
    class CUtf8CodeTypedBuffer : public IStrTypedBuffer
    {
    public:
        _tTextProps m_Props;    // 0x28
        int m_bColored;         // 0x40

        void GetMetrics(unsigned int index, _tCharMetrics *metrics) override;
        unsigned int GetCodeAt(unsigned int index) override;
        void GetPropsAt(unsigned int index, _tObjProps *props) override;
        bool EndOfStream(unsigned int index) override;
        ~CUtf8CodeTypedBuffer() override;
    };

    // blocks of text and images, one after the other (0x30 bytes)
    class CSubtextArrayTypedBuffer : public IStrTypedBuffer
    {
    public:
        unsigned int m_nBlocks;     // 0x28 (the blocks are m_pText)

        CSubtextArrayTypedBuffer(_EOBJTYPE *const *blocks, unsigned int count);
        void GetMetrics(unsigned int index, _tCharMetrics *metrics) override;
        unsigned int GetCodeAt(unsigned int index) override;
        void GetPropsAt(unsigned int index, _tObjProps *props) override;
        bool EndOfStream(unsigned int index) override;
        int IsLB(unsigned int index) override;
        ~CSubtextArrayTypedBuffer() override;

        int getCharacterAt(unsigned int index, _EOBJTYPE **block, unsigned int *place, unsigned int *number);
        _EOBJTYPE *GetObjAt(unsigned int index);
    };

    // draws a block of a DrawTextBlocks call
    class IDrawTextBlocksCl
    {
    public:
        virtual void DrawRectangle(int index, int x, int y, NamcoWorksApi::Types::nwRectT<int> *rect, _EOBJTYPE *block,
                                   float scaleX, float scaleY) = 0;
    };

    typedef int (TextRenderer::*CharCallback)(IStrTypedBuffer *buffer, int index, int x, int y,
                                              NamcoWorksApi::Types::nwRectT<int> *rect, void *user);
    typedef int (TextRenderer::*LineCallback)(IStrTypedBuffer *buffer, int first, int last,
                                              NamcoWorksApi::Types::nwRectT<int> &rect, void *user);

    class ILineExtentParser
    {
    public:
        virtual ~ILineExtentParser() {}                                                        // 0x00
        virtual void EndStreamToCrtPos(IStrTypedBuffer *buffer, int index);                    // 0x10
        virtual void NewLine(IStrTypedBuffer *buffer, int index);                              // 0x18
        virtual void EndLine(IStrTypedBuffer *buffer, int index, int end, _tCharMetrics *metrics);  // 0x20
        virtual int OpenCharacter(IStrTypedBuffer *buffer, int index, int x, _tCharMetrics *metrics);  // 0x28
        virtual int GetCrtW();                                                                  // 0x30
        virtual void MarkCrtAsVisited();                                                        // 0x38
        virtual int BuildCharacterAndGetWidth(IStrTypedBuffer *buffer, int index, int end, int x,
                                              _tCharMetrics *metrics, _tGetCharInfoCtxt *context);  // 0x40
        virtual void CloseLine();                                                               // 0x48
    };

    // measures one line (0xd8 bytes)
    class CLineExtentParserGetLineE : public ILineExtentParser
    {
    public:
        int m_iNextStart;           // 0x08: where the next line starts; -1 at the end
        int m_iUnused0c;            // 0x0c
        _tCrt m_End;                // 0x10: the line's last character
        CharCallback m_pfnChar;     // 0x20
        void *m_pUser;              // 0x30
        TextRenderer *m_pRenderer;  // 0x38
        int m_iMaxMinBase;          // 0x40
        int m_iMaxFontHeight;       // 0x44
        int m_iBreakMaxMinBase;     // 0x48: the two above at the last break
        int m_iBreakMaxFontHeight;  // 0x4c
        int m_iLastMinBase;         // 0x50
        int m_iLastFontHeight;      // 0x54
        int m_iTop;                 // 0x58: above the baseline (negative)
        int m_iBottom;              // 0x5c
        int m_iBreakTop;            // 0x60
        int m_iBreakBottom;         // 0x64
        _tCrt m_Break;              // 0x68: the last place the line can break after
        _tCrt m_Visited;            // 0x78
        _tCrt m_Crt;                // 0x88
        _tCrt m_Prev;               // 0x98
        NamcoWorksApi::Types::nwRectT<int> m_CharRect;  // 0xa8
        int m_iFirstX;              // 0xb8
        int m_iMaxWidth;            // 0xbc
        CRMInfoLen *m_pRMInfo;      // 0xc0
        _tCrt m_Truncate;           // 0xc8: where "..." goes

        CLineExtentParserGetLineE(CharCallback callback, void *user, TextRenderer *renderer, CRMInfoLen *rmInfo,
                                  int maxWidth);
        ~CLineExtentParserGetLineE() override;
        void EndStreamToCrtPos(IStrTypedBuffer *buffer, int index) override;
        void NewLine(IStrTypedBuffer *buffer, int index) override;
        void EndLine(IStrTypedBuffer *buffer, int index, int end, _tCharMetrics *metrics) override;
        int OpenCharacter(IStrTypedBuffer *buffer, int index, int x, _tCharMetrics *metrics) override;
        int GetCrtW() override;
        void MarkCrtAsVisited() override;
        int BuildCharacterAndGetWidth(IStrTypedBuffer *buffer, int index, int end, int x, _tCharMetrics *metrics,
                                      _tGetCharInfoCtxt *context) override;

        void resetLine();
        void recordLastBreak(int index, int x, int letterSpacing, int kerning);
        void setE(int index, int x, int letterSpacing, int kerning);
        void addCharMetricsToLine(_tCharMetrics *metrics);
        void openChar(IStrTypedBuffer *buffer, int index, int x, _tCharMetrics *metrics);
        void openImg(IStrTypedBuffer *buffer, int index, int x, _tCharMetrics *metrics);
    };

    // measures a line again, drawing each character (0x110 bytes)
    class CLineExtentParserDraw : public CLineExtentParserGetLineE
    {
    public:
        CharCallback m_pfnDraw;         // 0xd8
        void *m_pDrawUser;              // 0xe8
        TextRenderer *m_pDrawRenderer;  // 0xf0
        int m_iLineTop;                 // 0xf8
        int m_iLineBottom;              // 0xfc
        int m_iY;                       // 0x100
        int m_iLastIndex;               // 0x104
        int m_iX;                       // 0x108

        CLineExtentParserDraw();
        ~CLineExtentParserDraw() override;
        int OpenCharacter(IStrTypedBuffer *buffer, int index, int x, _tCharMetrics *metrics) override;
    };

    int m_iLetterSpacing;               // 0x00: 0x7fffffff takes the font's
    float m_fScaleX;                    // 0x04
    float m_fScaleY;                    // 0x08
    float m_fBaseScaleX;                // 0x0c
    float m_fBaseScaleY;                // 0x10
    Importers::Font *m_pFont;           // 0x18
    NamcoWorksApi::Types::Color m_Color;            // 0x20
    int m_iFlags;                       // 0x24: bit 0 while a plain string is drawn
    int m_eFillType;                    // 0x28
    NamcoWorksApi::Types::Color m_GradientColors[4];  // 0x2c

    static int st_DrawCalls;

    TextRenderer(Importers::Font *font, int letterSpacing, float scaleX, float scaleY, float baseScaleX, float baseScaleY);
    ~TextRenderer();

    void SetColor(Rendering::Renderer *renderer);
    void SetFillType(_EFILLTYPE type);
    void SetFontHeight(int height);
    int GetFontHeight() const;
    int GetLetterSpacing() const;
    static void StartTick();
    static void EndTick();

    void DrawString(const char *text, const NamcoWorksApi::Types::nwRectT<int> &rect, unsigned int flags, _tRMInfo *info);
    void DrawString(const NamcoWorksApi::Types::String &text, const NamcoWorksApi::Types::nwRectT<int> &rect,
                    unsigned int flags, _tRMInfo *info);
    void DrawString(NamcoWorksApi::Types::StringUTF8 *text, const NamcoWorksApi::Types::nwRectT<int> &rect,
                    unsigned int flags, _tRMInfo *info);
    void DrawStringLite(const char *text, int x, int y, int noBaseline, unsigned int flags);
    void DrawStringLite(const NamcoWorksApi::Types::String &text, int x, int y, int noBaseline, unsigned int flags);
    void DrawStringLite(unsigned int *text, unsigned int count, int x, int y, int noBaseline, unsigned int flags);
    void DrawStringFeedback(const char *text, const NamcoWorksApi::Types::nwRectT<int> &rect, int unused,
                            int (*feedback)(int, int, int, NamcoWorksApi::Types::nwRectT<int> *, void *), void *user,
                            _ETRHALLIGN hAlign, _ETRVALLIGN vAlign);
    void DrawStringFeedback(const unsigned int *text, const NamcoWorksApi::Types::nwRectT<int> &rect, int unused,
                            int (*feedback)(int, int, int, NamcoWorksApi::Types::nwRectT<int> *, void *), void *user,
                            _ETRHALLIGN hAlign, _ETRVALLIGN vAlign);
    void DrawTextBlocks(_EOBJTYPE *const *blocks, unsigned int count, const NamcoWorksApi::Types::nwRectT<int> &rect,
                        IDrawTextBlocksCl *drawer, _ETRHALLIGN hAlign, _ETRVALLIGN vAlign);
    void GetMetrics(const char *text, NamcoWorksApi::Types::nwRectT<int> *metrics, int unused);
    void GetMetrics(const unsigned int *text, NamcoWorksApi::Types::nwRectT<int> *metrics, int unused);
    void GetMetrics(const NamcoWorksApi::Types::String &text, NamcoWorksApi::Types::nwRectT<int> *metrics, int unused);
    int GetTextLength(const char *text);
    int GetTextLength(const unsigned int *text);
    int GetTextLength(const NamcoWorksApi::Types::String &text);
    void GetRestrictedMetrics(const char *text, const NamcoWorksApi::Types::nwRectT<int> *box,
                              NamcoWorksApi::Types::nwRectT<int> *metrics, int unused);
    void GetRestrictedMetrics(NamcoWorksApi::Types::StringUTF8 *text, const NamcoWorksApi::Types::nwRectT<int> *box,
                              NamcoWorksApi::Types::nwRectT<int> *metrics, int unused);
    void ModifyStringToFit(char *text, int width);
    void ModifyStringToFit(unsigned int *text, int length, int width);

    // the layout
    static void graphicsFlagsToAllignment(unsigned int flags, _ETRHALLIGN *hAlign, _ETRVALLIGN *vAlign);
    int getLineCW(_ETRHALLIGN hAlign, const NamcoWorksApi::Types::nwRectT<int> &rect, CLineExtentParserGetLineE &line);
    static int _GetKerningPair(Importers::Font *font, unsigned int first, unsigned int second);
    static void _CharMetrics_SetKePInfo(_tCharMetrics *metrics, unsigned int group, Importers::Font *font,
                                        unsigned int code, float scaleX, float scaleY);
    static void _getCharacterInformation(IStrTypedBuffer *buffer, unsigned int index, _tCharMetrics *metrics,
                                         _tGetCharInfoCtxt *context);
    void setGradientOnRect(NamcoWorksApi::Types::nwRectT<int> rect);
    template <class P> int enumLineExtent(IStrTypedBuffer *buffer, int width, int first, P *parser);
    int drawPlainString_ComputeHeight(IStrTypedBuffer *buffer, int width);
    bool drawPlainString_SecondStage(CharCallback drawChar, LineCallback drawLine, void *user, int top, int bottom,
                                     int x, int y, int lineY, IStrTypedBuffer *buffer,
                                     const NamcoWorksApi::Types::nwRectT<int> &rect, int first, int last, int width);
    void drawPlainString(IStrTypedBuffer *buffer, const NamcoWorksApi::Types::nwRectT<int> &rect, int unused,
                         CharCallback measureChar, CharCallback drawChar, LineCallback drawLine, void *user,
                         _ETRHALLIGN hAlign, _ETRVALLIGN vAlign, CRMInfoLen &rmInfo, unsigned int gradient);
    void drawPlainString(const char *text, const NamcoWorksApi::Types::nwRectT<int> &rect, int unused,
                         _ETRHALLIGN hAlign, _ETRVALLIGN vAlign, _tRMInfo *info);
    void drawPlainString(NamcoWorksApi::Types::StringUTF8 *text, const NamcoWorksApi::Types::nwRectT<int> &rect,
                         int unused, _ETRHALLIGN hAlign, _ETRVALLIGN vAlign, _tRMInfo *info);
    void getContainerMetrics(NamcoWorksApi::Types::nwRectT<int> *metrics, IStrTypedBuffer *buffer);
    void execStringLiteTyped_Draw(unsigned int code, int x, int y, void *unused,
                                  const NamcoWorksApi::Types::nwRectT<int> &metrics);
    void execStringLiteTyped_AddToBB(unsigned int code, int x, int y, void *box,
                                     const NamcoWorksApi::Types::nwRectT<int> &metrics);
    template <class T> void drawStringLiteTyped(const T *text, int count, int x, int y, int noBaseline, unsigned int flags);
    template <class B, class T> int openLineCBK_drawUtf8Line(IStrTypedBuffer *buffer, int first, int last,
                                                             NamcoWorksApi::Types::nwRectT<int> &rect, void *user);
    int openLineCBK_addMeasureRect(IStrTypedBuffer *buffer, int first, int last, NamcoWorksApi::Types::nwRectT<int> &rect,
                                   void *user);
    int parseTextChars_Render(IStrTypedBuffer *buffer, int index, int x, int y, NamcoWorksApi::Types::nwRectT<int> *rect,
                              void *user);
    int parseTextChars_RenderObj(IStrTypedBuffer *buffer, int index, int x, int y,
                                 NamcoWorksApi::Types::nwRectT<int> *rect, void *user);
    int parseTextChars_RenderFeedback(IStrTypedBuffer *buffer, int index, int x, int y,
                                      NamcoWorksApi::Types::nwRectT<int> *rect, void *user);
    int parseTextChars_GetMetrics(IStrTypedBuffer *buffer, int index, int x, int y,
                                  NamcoWorksApi::Types::nwRectT<int> *rect, void *user);
    template <class T> void modifyTypedBufferToFit(T *text, int length, int width);
    template <class T> static int _openDrawOutline_StrFit(int index, int x, int y, NamcoWorksApi::Types::nwRectT<int> *rect,
                                                          void *user);
};

} } }
