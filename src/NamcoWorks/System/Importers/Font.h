// NamcoWorks::System::Importers: the fonts (libfmk.so, arm64). Font is the base the text renderer draws with;
// TrueTypeFace is a .ttf file opened in FreeType, and FontTtf (a .fnt file) draws with a list of faces, the first
// that has a character giving it, its glyphs rendered into 512x512 alpha textures as they are first asked for.
#pragma once
#include "NamcoWorks/System/Importers/DataImporter.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorksApi/Types/Array.h"
#include "NamcoWorksApi/Types/HashMap.h"
#include "NamcoWorksApi/Types/Rect.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_SYNTHESIS_H

namespace NamcoWorks { namespace System { namespace Importers {

class ImageData;

// 0x1f84b8: the needle anywhere in the text, letters compared with bit 0x20 set (so as lower case)
const char *StrCaseStr(const char *text, const char *needle);
// 0x1f8450: the height of a new row of glyphs for one this high
int ExtendedHeight(int height);

// The base (0x150 bytes): every function does nothing
class Font : public Resources::ResourceData
{
public:
    static Reflection::ClassDesc *CD;

    Font();
    ~Font() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;

    virtual void Load(NamcoWorksApi::Streams::Stream *stream, int param1, int param2, int param3);  // 0x80
    virtual void Load(NamcoWorksApi::Streams::Stream *stream);                                      // 0x88
    virtual int GetSpaceSize();                                                                     // 0x90
    virtual int GetFontHeight();                                                                    // 0x98
    virtual int GetMinBase();                                                                       // 0xa0
    virtual unsigned int DrawCharacter(unsigned int character, int x, int y, float scaleX, float scaleY);  // 0xa8
    virtual int GetLetterSpacing();                                                                 // 0xb0: -1
    virtual unsigned int GetCharacterMetrics(unsigned int character, NamcoWorksApi::Types::nwRectT<int> *metrics);  // 0xb8
    virtual int GetKerningPair(unsigned int first, unsigned int second);                            // 0xc0
    virtual void SetSize(int size);                                                                 // 0xc8
    virtual int GetSize();                                                                          // 0xd0
    virtual void SetTextureFiltering(Rendering::TextureFiltering_t filtering);                      // 0xd8
};

// A TrueType file in FreeType (0x168 bytes); its bytes stay in memory for the face
class TrueTypeFace : public Resources::ResourceData
{
public:
    FT_Face m_pFace;                // 0x150
    unsigned char *m_pFileData;     // 0x158: malloc'd
    long long m_nFileSize;          // 0x160

    static Reflection::ClassDesc *CD;
    static FT_Library m_FT_Lib;     // 0x5bd9e0
    static bool m_bLibraryLoaded;   // 0x5bd9d9

    TrueTypeFace();
    ~TrueTypeFace() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;

    static void LoadFreetypeLibrary(const char *unused);
    static void UnloadFreetypeLibrary();
};

// Type 15 (.ttf)
class TrueTypeFaceImporter : public DataImporter
{
public:
    static Reflection::ClassDesc *CD;

    ~TrueTypeFaceImporter() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    bool CanHandleType(const int &type) override;
    bool Import(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData **data, const IO::FileDescriptor &file) override;
};

// 0x1f0 bytes
class FontTtf : public Font
{
public:
    struct _tGlyphPage;

    // A rendered character (0x38 bytes)
    struct _tTrueTypeGlyph {
        bool m_bLoaded;                                 // 0x00
        int m_iPage;                                    // 0x04: -1 until it has a block
        unsigned int m_nGlyphIndex;                     // 0x08: in its face
        int m_iAdvance;                                 // 0x0c: pixels, rounded up
        NamcoWorksApi::Types::nwRectT<int> *m_pBlock;   // 0x10: its place in the page, one pixel in from its block
        int m_iWidth, m_iHeight;                        // 0x18: pixels, rounded up
        int m_iBearingX, m_iBearingY;                   // 0x20
        FontTtf *m_pFont;                               // 0x28
        FT_Face m_pFace;                                // 0x30

        _tTrueTypeGlyph();
        ~_tTrueTypeGlyph();
        void Unload();
        void Preload(unsigned int glyphIndex, FT_Face face, const unsigned int &size, const int &style, bool render,
                     bool upload, unsigned int loadFlags);
        void WriteGlyphImageData(const FT_Bitmap &bitmap, const NamcoWorksApi::Types::nwRectT<int> *block,
                                 _tGlyphPage *page, bool upload);
    };

    // A row of a page (0x48 bytes), its blocks taken from the left
    struct _tGlyphRow {
        NamcoWorksApi::Types::nwRectT<int> m_Rect;                          // 0x00
        int m_iUsed;                                                        // 0x10: width taken
        NamcoWorksApi::Types::Array<NamcoWorksApi::Types::nwRectT<int> *> m_Blocks;    // 0x18

        _tGlyphRow();
        _tGlyphRow(const int &x, const int &y, const int &width, const int &height);
        ~_tGlyphRow();
        NamcoWorksApi::Types::nwRectT<int> *GetBlock(const NamcoWorksApi::Types::nwPointT<int> &size);
    };

    // A texture of glyphs (0x50 bytes), its rows taken from the bottom up
    struct _tGlyphPage {
        bool m_bFilteringDirty;                         // 0x00: the font's filtering is set when it is next drawn
        ImageData *m_pImage;                            // 0x08: GL_ALPHA
        unsigned char *m_pPixels;                       // 0x10: the page as drawn into; copied to the image
        int m_iWidth;                                   // 0x18
        int m_iFreeHeight;                              // 0x1c: the height not yet given to rows
        NamcoWorksApi::Types::Array<_tGlyphRow *> m_Rows;   // 0x20

        _tGlyphPage();
        _tGlyphPage(const int &width, const int &height);
        ~_tGlyphPage();
        bool CreatePageTexture();
        _tGlyphRow *ExtendCache(const NamcoWorksApi::Types::nwPointT<int> &size);
        NamcoWorksApi::Types::nwRectT<int> *GetBlock(const NamcoWorksApi::Types::nwPointT<int> &size);
    };

    int m_iSize;                    // 0x150: 1
    int m_iStyle;                   // 0x154: bit 0 bold, bit 1 italic (made by FreeType when the face is not)
    int m_iSpaceSize;               // 0x158: 1
    int m_iLetterSpacing;           // 0x15c: 1
    int m_iMinBase;                 // 0x160: 0x80000001
    int m_iFontHeight;              // 0x164: 1
    NamcoWorksApi::Types::Array<TrueTypeFace *> m_Faces;    // 0x168
    int m_iLoadFlags;               // 0x198: FreeType load flags added when the glyph is not made bold or italic
    NamcoWorksApi::Types::HashMap<int, _tTrueTypeGlyph *> m_Glyphs;     // 0x1a0: by packed UTF-8 character
    NamcoWorksApi::Types::Array<_tGlyphPage *> m_Pages;     // 0x1b0
    bool m_bFilteringChanged;       // 0x1e0
    Rendering::TextureFiltering_t m_iTextureFiltering;      // 0x1e4: not set until SetTextureFiltering
    bool m_bFinishedLoadingPartialFont;                     // 0x1e8: characters loaded after this are logged

    static Reflection::ClassDesc *CD;
    static NamcoWorksApi::Types::Array<FontTtf *> m_TTF_Fonts;  // 0x5bd9a0: every .fnt loaded
    static int m_iDPI;                                          // 0x5ba180: 96
    static bool m_bUseFixedDPI;                                 // 0x5bd9d8

    FontTtf();
    ~FontTtf() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;

    void Load(NamcoWorksApi::Streams::Stream *stream, int param1, int param2, int param3) override;
    void Load(NamcoWorksApi::Streams::Stream *stream) override;
    int GetSpaceSize() override;
    int GetFontHeight() override;
    int GetMinBase() override;
    unsigned int DrawCharacter(unsigned int character, int x, int y, float scaleX, float scaleY) override;
    int GetLetterSpacing() override;
    unsigned int GetCharacterMetrics(unsigned int character, NamcoWorksApi::Types::nwRectT<int> *metrics) override;
    int GetKerningPair(unsigned int first, unsigned int second) override;
    void SetSize(int size) override;
    int GetSize() override;
    void SetTextureFiltering(Rendering::TextureFiltering_t filtering) override;

    void Load(const NamcoWorksApi::Types::String &location, NamcoWorksApi::Types::String *faces, const int &letterSpacing,
              const int &size, const int &style);
    _tTrueTypeGlyph *GetGlyphByChar(const unsigned int &character, bool utf8, bool render, bool upload);
    int GetWidthFromChar(const unsigned int &character);
    int GetHeightFromChar(const unsigned int &character);
    NamcoWorksApi::Types::nwRectT<int> *GetBlock(const NamcoWorksApi::Types::nwPointT<int> &size, int &page, _tGlyphPage *&glyphPage);
    _tGlyphPage *CreateGlyphPage();
    void UpdateTextures();
    void ReLoadFontOnContexDestroyed();
    void SetFinishedLoadingPartialFont();
    void SetLoadFlags(int flags);

    static void AddStringToFontLibrary(unsigned int *characters, int count, bool unused);
    static void SetDPI(int dpi);
    static int GetDPI();
    static void SetUseFixedDPI(bool fixed);
    static bool GetUseFixedDPI();
};

// Type 16 (.fnt): the number of faces, their files, the style, the size (the letter spacing after it is not read)
class FontTtfImporter : public DataImporter
{
public:
    static Reflection::ClassDesc *CD;

    ~FontTtfImporter() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    bool CanHandleType(const int &type) override;
    bool Import(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData **data, const IO::FileDescriptor &file) override;
};

} } }
