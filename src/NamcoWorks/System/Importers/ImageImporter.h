// NamcoWorks::System::Importers::ImageData and ImageImporter: images (PNG, JPEG, PVR, ETC1 and the engine's own format)
#pragma once
#include "NamcoWorks/System/Importers/DataImporter.h"
#include "NamcoWorksApi/Types/Color.h"

namespace NamcoWorks { namespace System { namespace Importers {

// The pixels of an image and the settings for its texture (0x340 bytes). Pixels are kept from the bottom row up.
class ImageData : public Resources::ResourceData
{
public:
    Reflection::nw_property_int m_iWidth;               // 0x150: "Width", read only
    Reflection::nw_property_int m_iHeight;              // 0x168: "Height", read only
    int m_nTextureWidth;                                // 0x180: the width rounded up to a power of 2
    int m_nTextureHeight;                               // 0x184
    int m_nUnpackAlignment;                             // 0x188: 4, or 1 for PNG and JPEG
    Reflection::nw_property_enum m_iTextureFormat;      // 0x190: "Format", the GL pixel type
    Reflection::nw_property_enum m_iInternalFormat;     // 0x1b8: "Internal format", the GL format
    Reflection::nw_property_int m_iDataSize;            // 0x1e0: "Size", read only
    Reflection::nw_property_enum m_bCompressed;         // 0x1f8: "Compressed", Yes/No
    Reflection::nw_property_bool m_bAutoMipmaps;        // 0x220: "Mipmaps"
    Reflection::nw_property_int m_nMagFiltering;        // 0x248: "Filtering"
    Reflection::nw_property_int m_nMinFiltering;        // 0x260: "Min Filtering"
    Reflection::nw_property_bool m_bSerializePixelData; // 0x278: "Serialize pixel data"
    Reflection::nw_property m_pSerializedPixels;        // 0x2a0: "Serialized pixels", hidden; stands for the pixels
    Reflection::nw_property_enum m_iWrapping;           // 0x2b8: "Wrapping", Repeat 0 or Clamp 1
    Reflection::nw_property_bool m_bHasAlpha;           // 0x2e0: "Has alpha"
    NamcoWorksApi::Types::Array<unsigned char *> m_Mipmaps;   // 0x308
    unsigned char *m_pPixels;                           // 0x338

    static Reflection::ClassDesc *CD;

    ImageData();
    ImageData(const int &width, const int &height, const NamcoWorksApi::Types::Color &color);
    ~ImageData() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    void DoAddProperties() override;
    Reflection::nwObject *Clone() override;
    bool OnSerializingProperty(NamcoWorksApi::Streams::Stream *stream, Reflection::nw_property *property) override;
    bool OnDeserializingProperty(NamcoWorksApi::Streams::Stream *stream, Reflection::nw_property *property) override;

    static int NormalizeImageDimension(const int &size);
    void ClearTexDataWithoutTextureDestroy();
    bool HasAlpha();
    NamcoWorksApi::Types::Color GetPixel(const int &x, const int &y);
    NamcoWorksApi::Types::Color GetPixelf(const float &u, const float &v);
    void SetPixel(const int &x, const int &y, NamcoWorksApi::Types::Color &color, int channel);
    void SetPixelf(const float &u, const float &v, NamcoWorksApi::Types::Color &color, int channel);
    void GetRowPixels(const int &row, NamcoWorksApi::Types::Array<NamcoWorksApi::Types::Color> &pixels);
    void SetRowPixels(const int &row, NamcoWorksApi::Types::Array<NamcoWorksApi::Types::Color> &pixels);
    void GetColumnPixels(const int &column, NamcoWorksApi::Types::Array<NamcoWorksApi::Types::Color> &pixels);
    void SetColumnPixels(const int &column, NamcoWorksApi::Types::Array<NamcoWorksApi::Types::Color> &pixels);
    void CopyPixels(ImageData *source, int channel);
    void Fill(const NamcoWorksApi::Types::Color &color);
    void ReplaceColor(const NamcoWorksApi::Types::Color &from, const NamcoWorksApi::Types::Color &to, bool ignoreAlpha);

private:
    void SetUp();
};

// Type 1 (images)
class ImageImporter : public DataImporter
{
public:
    static Reflection::ClassDesc *CD;
    static bool m_bETC1Support;     // ETC1 textures go to the renderer as they are; otherwise they are decoded here

    ~ImageImporter() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    bool CanHandleType(const int &type) override;
    bool Import(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData **data, const IO::FileDescriptor &file) override;
    bool Export(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData *data) override;

    static void Init();
    bool IsNativeFormat(NamcoWorksApi::Streams::Stream *stream);
    bool IsPVRFormat(NamcoWorksApi::Streams::Stream *stream);
    bool IsETC1Format(NamcoWorksApi::Streams::Stream *stream);
    bool IsPNGFormat(NamcoWorksApi::Streams::Stream *stream);
    bool IsJPGFormat(NamcoWorksApi::Streams::Stream *stream);
    bool ImportPVR(NamcoWorksApi::Streams::Stream *stream, ImageData *image);
    bool ImportETC1(NamcoWorksApi::Streams::Stream *stream, ImageData *image);
    bool ImportPNG(NamcoWorksApi::Streams::Stream *stream, ImageData *image);
    bool ImportJPG(NamcoWorksApi::Streams::Stream *stream, ImageData *image);
    static bool ExportPNG(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData *data);
};

} } }

// The library's free functions for the formats
bool IsFilePNG(unsigned char *header);
bool DecompressPNG(unsigned char *data, unsigned int size, unsigned char **pixels, unsigned int *pixelSize, unsigned int *width,
                   unsigned int *height, bool *hasAlpha);
void read_big_endian_2byte_word(unsigned short *result, unsigned short value);
void read_big_endian_4byte_word(unsigned int *result, unsigned int value);
void decompressBlockDiffFlip(unsigned int block1, unsigned int block2, unsigned char *image, int width, int height, int x, int y);
void j_putRGBScanline(unsigned char *line, int width, unsigned char *image, int row);
void j_putGrayScanlineToRGB(unsigned char *line, int width, unsigned char *image, int row);
