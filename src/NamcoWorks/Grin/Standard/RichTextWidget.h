// NamcoWorks::Grin::Standard::RichTextWidget (libfmk.so, arm64): text with markup. BuildRTObject parses the text as
// XML into blocks of text (in the font, zoom and colour of the <font> tags around them; <fd/> goes back to the
// defaults), images (<image name=... verticalAlign=... scalex=... scaley=... zoomReference="font"
// wrapping="singleLine"/>) and links (<hyperlink address=...>). The text renderer lays the blocks out in the widget and
// each run of a block on a line becomes a region, drawn on paint; a run of linked text becomes a HyperLink child.
#pragma once
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/System/Text/TextRenderer.h"

class TiXmlNode;
class TiXmlElement;
class TiXmlText;

namespace NamcoWorks { namespace Grin { namespace Standard {

class HyperLink;

class RichTextWidget : public Widget
{
public:
    // a link's address (strdup'ed), from <hyperlink address=...>
    struct HyperlinkDescriptor
    {
        char *m_szAddress;      // 0x00
    };

    // a text block (0x40 bytes): a text renderer block with the link it is in
    struct TextObject
    {
        System::Text::TextRenderer::_EOBJTYPE m_Block;     // 0x00
        HyperlinkDescriptor *m_pLink;                       // 0x38
    };

    // a run of one block on one line (0x20 bytes)
    struct _tDrawRegion
    {
        System::Text::TextRenderer::_EOBJTYPE *m_pBlock;   // 0x00
        int m_iFirst;                                       // 0x08: the run's first place in the whole text
        int m_iLast;                                        // 0x0c
        NamcoWorksApi::Types::nwRectT<int> m_Rect;          // 0x10: in the widget

        _tDrawRegion() : m_pBlock(nullptr), m_iFirst(0), m_iLast(0) {}
    };

    // the text renderer's drawer: each piece it places goes to the widget's regions
    class CDrawTextBlocksInWidget : public System::Text::TextRenderer::IDrawTextBlocksCl
    {
    public:
        RichTextWidget *m_pWidget;      // 0x08

        void DrawRectangle(int index, int x, int y, NamcoWorksApi::Types::nwRectT<int> *rect,
                           System::Text::TextRenderer::_EOBJTYPE *block, float scaleX, float scaleY) override;
        virtual ~CDrawTextBlocksInWidget();
    };

    System::Text::TextRenderer::_ETRHALLIGN m_eHAlign;      // 0x540: left
    System::Text::TextRenderer::_ETRVALLIGN m_eVAlign;      // 0x544: top
    NamcoWorksApi::Types::Color m_CustomColor;              // 0x548: white; all text in it while m_bUseCustomColor
    bool m_bUseCustomColor;                                 // 0x54c
    HyperlinkDescriptor *m_pCrtLink;                        // 0x550: the link being read
    NamcoWorksApi::Types::Array<HyperlinkDescriptor *> m_Links;                     // 0x558
    NamcoWorksApi::Types::Array<System::Text::TextRenderer::_EOBJTYPE *> m_Blocks;  // 0x588
    unsigned char m_Flags;                                  // 0x5b8: bit 0: m_Bounds is set
    NamcoWorksApi::Types::nwRectT<int> m_Bounds;            // 0x5bc: around every piece placed
    _tDrawRegion m_CrtRegion;                               // 0x5d0: the run being gathered
    NamcoWorksApi::Types::Array<_tDrawRegion> m_Regions;    // 0x5f0
    NamcoWorksApi::Types::Array<HyperLink *> m_HyperLinks;  // 0x620: the children made for linked runs
    System::Text::TextRenderer::_tTextProps m_CrtTextProps;     // 0x650: for the text being read
    System::Text::TextRenderer::_tTextProps m_DefTextProps;     // 0x668: zoom 1, white, no font

    static System::Reflection::ClassDesc *CD;

    RichTextWidget(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~RichTextWidget() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    int OnUpdate(long long ticks) override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPrePaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnResize() override;
    void SetFont(System::Importers::Font *font) override;

    void BuildRTObject(const char *text);
    void SetHAllign(System::Text::TextRenderer::_ETRHALLIGN align);
    void SetVAllign(System::Text::TextRenderer::_ETRVALLIGN align);
    void SetUseCustomColor(bool use, NamcoWorksApi::Types::Color color);
    System::Text::TextRenderer::_tTextProps *GetCrtTextProperties();

    void buildRTObject(TiXmlNode *node);
    void buildRTObjectText(TiXmlText *text);
    void buildRTObjectElement(TiXmlElement *element);
    void buildRTObjectElementFont(TiXmlElement *element);
    void buildRTObjectElementImg(TiXmlElement *element);
    void buildRTObjectElementHyperlink(TiXmlElement *element);
    void closeRTObjectElement(TiXmlElement *element);
    System::Importers::Font *openFont(const char *name);
    void delRTInfo();
    void flushRenderingInfo();
    void rebuildRTDrawInfo();
    void addRectangleToRegions(int index, System::Text::TextRenderer::_EOBJTYPE *block,
                               NamcoWorksApi::Types::nwRectT<int> *rect);
    void recordRectangleAreaToRegions();
    void recordHyperlinkTextW();
    void recordHyperlinkImgW();
    void drawRectangleRegions();

    static char *_buildTextObjFromTE(const char *text);
    static void _addchar(char **buffer, unsigned int *size, unsigned int *count, char c);
    static void _dbgOutputXMLText(const char *text);
    static void _dbgOutputXMLTextNode(TiXmlNode *node, int depth);
    static void _dbgOutputXMLTextInfo(TiXmlNode *node, int depth);
};

} } }
