// libpng 1.2 includes setjmp.h itself and refuses to build when it was included before it
#include <png.h>
#include <cstdio>
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/IO/FileSystem.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "Platform/Log.h"
#include <cstdlib>
#include <cstring>
#include <cmath>
extern "C" {
#include <jpeglib.h>
}

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Streams::Stream;

// ======================================================================== the library's helpers for the formats

// 0x44cb80
bool IsFilePNG(unsigned char *header)
{
    return png_sig_cmp(header, 0, 8) == 0;
}

// 0x44cab8
static png_voidp malloc_PNG(png_structp, png_size_t size)
{
    return malloc(size);
}

// 0x44cac0
static void free_PNG(png_structp, png_voidp pointer)
{
    free(pointer);
}

// Where fn_read_PNG reads from: the next byte, the size and how much was read
struct PNGSource
{
    unsigned char *m_pNext;
    unsigned int m_nSize;
    unsigned int m_nRead;
};

// 0x44cac8
static void fn_read_PNG(png_structp png, png_bytep out, png_size_t length)
{
    PNGSource *source = (PNGSource *)png_get_io_ptr(png);
    if (length + source->m_nRead <= (png_size_t)source->m_nSize) {
        memcpy(out, source->m_pNext, length);
        source->m_pNext += length;
        source->m_nRead += (unsigned int)length;
        return;
    }
    png_error(png, "read attempt out of given memory");
}

// 0x44cb5c: never installed by the game
void fn_error_PNG(png_structp png, png_const_charp)
{
    if (png == nullptr)
        return;
    longjmp(png_jmpbuf(png), 1);
}

// 0x44cb7c: never installed by the game
void fn_warning_PNG(png_structp, png_const_charp)
{
}

// 0x44cba8: always 4 bytes a pixel (gray and palette images become RGB, a filler alpha of 255 is added when there is no
// alpha channel), rows from the bottom up. "hasAlpha" is the alpha bit of the file's colour type, so a palette with
// transparency counts as no alpha (its transparency is not used).
bool DecompressPNG(unsigned char *data, unsigned int size, unsigned char **pixels, unsigned int *pixelSize, unsigned int *width,
                   unsigned int *height, bool *hasAlpha)
{
    if (pixels == nullptr)
        return false;
    png_structp png = png_create_read_struct_2(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr, nullptr, malloc_PNG, free_PNG);
    if (png == nullptr)
        return false;
    png_infop info = png_create_info_struct(png);
    if (info == nullptr) {
        png_destroy_read_struct(&png, nullptr, nullptr);
        return false;
    }
    if (setjmp(png_jmpbuf(png)) != 0) {
        png_destroy_read_struct(&png, &info, nullptr);
        return false;
    }
    PNGSource source;
    source.m_pNext = data;
    source.m_nSize = size;
    source.m_nRead = 0;
    png_set_read_fn(png, &source, fn_read_PNG);
    png_read_info(png, info);
    png_uint_32 imageWidth, imageHeight;
    int depth, colorType, interlace;
    png_get_IHDR(png, info, &imageWidth, &imageHeight, &depth, &colorType, &interlace, nullptr, nullptr);
    if ((colorType & 1) != 0)
        png_set_palette_to_rgb(png);
    if ((colorType >> 1 & 1) == 0)
        png_set_gray_to_rgb(png);
    if (depth == 16)
        png_set_strip_16(png);
    if (depth < 8)
        png_set_packing(png);
    if ((colorType >> 2 & 1) == 0)
        png_set_filler(png, 0xff, PNG_FILLER_AFTER);
    png_read_update_info(png, info);
    unsigned int bytes = (unsigned int)imageWidth * 4 * (unsigned int)imageHeight;
    if (hasAlpha != nullptr)
        *hasAlpha = (colorType >> 2 & 1) != 0;
    if (width != nullptr)
        *width = (unsigned int)imageWidth;
    if (height != nullptr)
        *height = (unsigned int)imageHeight;
    if (pixelSize != nullptr)
        *pixelSize = bytes;
    unsigned char *buffer = new unsigned char[bytes];
    *pixels = buffer;
    png_bytep *rows = (png_bytep *)malloc((size_t)imageHeight * sizeof(png_bytep));
    for (png_uint_32 row = 1; row <= imageHeight; row++)
        rows[row - 1] = buffer + (size_t)((unsigned int)imageWidth * 4) * (size_t)(imageHeight - row);
    png_read_image(png, rows);
    free(rows);
    png_destroy_read_struct(&png, &info, nullptr);
    return true;
}

// 0x2f8a68
void read_big_endian_2byte_word(unsigned short *result, unsigned short value)
{
    *result = (unsigned short)(value >> 8 | value << 8);
}

// 0x2f8a7c: puts the bytes back in the order they were given, so the value is unchanged
void read_big_endian_4byte_word(unsigned int *result, unsigned int value)
{
    *result = (value & 0xff) | ((value >> 8 & 0xff) | ((value >> 16 & 0xff) | (value >> 24) << 8) << 8) << 8;
}

// The ETC1 modifier tables: each of the 8 tables twice, as the library keeps them
static const int compressParams[16][4] = {
    { -8, -2, 2, 8 }, { -8, -2, 2, 8 }, { -17, -5, 5, 17 }, { -17, -5, 5, 17 },
    { -29, -9, 9, 29 }, { -29, -9, 9, 29 }, { -42, -13, 13, 42 }, { -42, -13, 13, 42 },
    { -60, -18, 18, 60 }, { -60, -18, 18, 60 }, { -80, -24, 24, 80 }, { -80, -24, 24, 80 },
    { -106, -33, 33, 106 }, { -106, -33, 33, 106 }, { -183, -47, 47, 183 }, { -183, -47, 47, 183 }
};
static const int unscramble[4] = { 2, 3, 1, 0 };

int compressParamsEnc[16][4];

// 0x2f88d8: fills the encoder's copy of the tables (the game has no encoder that uses it)
int readCompressParamsEnc()
{
    for (int i = 0; i < 16; i++)
        for (int j = 0; j < 4; j++)
            compressParamsEnc[i][j] = compressParams[i][j];
    return 1;
}

static unsigned char ClampETC(int value)
{
    if (value < 0)
        return 0;
    if (255 < value)
        return 255;
    return (unsigned char)value;
}

// One sub-block: "count" pixels in columns of "rows" pixels each, starting at "first" (pixel indices go down each
// column, x * 4 + y), written as RGB from "out" with a stride of "width" pixels
static void PaintETCSubBlock(unsigned int block2, unsigned char *out, int width, int first, int columns, int rows, int table,
                             int red, int green, int blue)
{
    unsigned int msb = block2 >> 16, lsb = block2 & 0xffff;
    for (int column = 0; column < columns; column++) {
        unsigned char *pixel = out + column * 3;
        for (int row = 0; row < rows; row++) {
            unsigned int index = (unsigned int)(first + column * 4 + row);
            int modifier = compressParams[table][unscramble[(msb >> (index & 0x1f) & 1) << 1 | (lsb >> (index & 0x1f) & 1)]];
            pixel[0] = ClampETC(red + modifier);
            pixel[1] = ClampETC(green + modifier);
            pixel[2] = ClampETC(blue + modifier);
            pixel += width * 3;
        }
    }
}

// 0x2f8aa0: one 4x4 ETC1 block into an RGB image (the reference decoder). In differential mode the second colour's
// 5 bits are widened from its low 5 bits shifted up and its low 8 bits shifted down, as the library does it.
void decompressBlockDiffFlip(unsigned int block1, unsigned int block2, unsigned char *image, int width, int, int x, int y)
{
    int start = y * width;
    bool flip = (block1 & 1) != 0;
    int r1, g1, b1, r2, g2, b2;
    if ((block1 & 2) == 0) {
        unsigned int c;
        c = block1 >> 28; r1 = (int)(c | c << 4);
        c = block1 >> 24 & 0xf; r2 = (int)(c | c << 4);
        c = block1 >> 20 & 0xf; g1 = (int)(c | c << 4);
        c = block1 >> 16 & 0xf; g2 = (int)(c | c << 4);
        c = block1 >> 12 & 0xf; b1 = (int)(c | c << 4);
        c = block1 >> 8 & 0xf; b2 = (int)(c | c << 4);
    } else {
        unsigned int red = block1 >> 27, green = block1 >> 19 & 0x1f, blue = block1 >> 11 & 0x1f;
        r1 = (int)(red << 3 | block1 >> 29);
        g1 = (int)(green << 3 | green >> 2);
        b1 = (int)(blue << 3 | blue >> 2);
        unsigned long long wide = block1;
        red = red + (unsigned int)(int)((long long)(wide << 37) >> 61);
        green = green + (unsigned int)(int)((long long)(wide << 45) >> 61);
        blue = blue + (unsigned int)(int)((long long)(wide << 53) >> 61);
        r2 = (int)((red & 0x1f) << 3 | (red & 0xff) >> 2);
        g2 = (int)((green & 0x1f) << 3 | (green & 0xff) >> 2);
        b2 = (int)((blue & 0x1f) << 3 | (blue & 0xff) >> 2);
    }
    int table1 = (int)((block1 >> 5 & 7) << 1);
    int table2 = (int)((block1 >> 2 & 7) << 1);
    unsigned char *base = image + (start + x) * 3;
    if (!flip) {
        PaintETCSubBlock(block2, base, width, 0, 2, 4, table1, r1, g1, b1);
        PaintETCSubBlock(block2, base + 2 * 3, width, 8, 2, 4, table2, r2, g2, b2);
    } else {
        PaintETCSubBlock(block2, base, width, 0, 4, 2, table1, r1, g1, b1);
        PaintETCSubBlock(block2, base + 2 * width * 3, width, 2, 4, 2, table2, r2, g2, b2);
    }
}

// 0x447028: an RGB line into row "row" of an RGB image
void j_putRGBScanline(unsigned char *line, int width, unsigned char *image, int row)
{
    unsigned char *out = image + row * width * 3;
    for (int i = 0; i < width; i++) {
        out[i * 3] = line[i * 3];
        out[i * 3 + 1] = line[i * 3 + 1];
        out[i * 3 + 2] = line[i * 3 + 2];
    }
}

// 0x44714c: a gray line into row "row" of an RGB image
void j_putGrayScanlineToRGB(unsigned char *line, int width, unsigned char *image, int row)
{
    unsigned char *out = image + row * width * 3;
    for (int i = 0; i < width; i++) {
        out[i * 3] = line[i];
        out[i * 3 + 1] = line[i];
        out[i * 3 + 2] = line[i];
    }
}

// 0x446fcc
void init_source(jpeg_decompress_struct *)
{
}

// 0x446fd0: the whole file is in memory, so running out is a fatal error (JERR_INPUT_EMPTY)
boolean fill_input_buffer(jpeg_decompress_struct *info)
{
    info->err->msg_code = 0x29;
    info->err->error_exit((j_common_ptr)info);
    return 1;
}

// 0x446ffc
void skip_input_data(jpeg_decompress_struct *info, long count)
{
    jpeg_source_mgr *source = info->src;
    if (0 < count) {
        source->next_input_byte += count;
        source->bytes_in_buffer -= (size_t)count;
    }
}

// 0x447024
void term_source(jpeg_decompress_struct *)
{
}

// 0x44749c: reads from memory (libjpeg 6a has no memory source of its own)
void jpeg_mem_src(jpeg_decompress_struct *info, void *data, long size)
{
    jpeg_source_mgr *source = info->src;
    if (source == nullptr) {
        source = (jpeg_source_mgr *)info->mem->alloc_small((j_common_ptr)info, JPOOL_PERMANENT, sizeof(jpeg_source_mgr));
        info->src = source;
    }
    source->init_source = init_source;
    source->fill_input_buffer = fill_input_buffer;
    source->skip_input_data = skip_input_data;
    source->resync_to_restart = jpeg_resync_to_restart;
    source->term_source = term_source;
    source->bytes_in_buffer = (size_t)size;
    source->next_input_byte = (const JOCTET *)data;
}

// The error manager ImportJPG gives libjpeg: a fatal error jumps back into it
struct JPEGErrorManager
{
    jpeg_error_mgr m_Manager;
    jmp_buf m_Jump;
};

// 0x2ee60c
static void JPEGErrorExit(j_common_ptr info)
{
    JPEGErrorManager *manager = (JPEGErrorManager *)info->err;
    char message[JMSG_LENGTH_MAX];
    manager->m_Manager.format_message(info, message);
    _nwKrnOutPrintfI("JPEG Fatal Error: %s\n", message);
    longjmp(manager->m_Jump, 1);
}

namespace NamcoWorks { namespace System { namespace Importers {

using Reflection::ClassDesc;
using Reflection::ClassLibrary;

ClassDesc *ImageData::CD;
ClassDesc *ImageImporter::CD;
bool ImageImporter::m_bETC1Support;

// ======================================================================== ImageData

// The lists of the enum properties and the defaults both constructors set
void ImageData::SetUp()
{
    m_Mipmaps.m_nCount = 0;
    m_bHasAlpha = true;
}

// 0x386804
ImageData::ImageData()
{
    SetUp();
    m_iWidth = 0;
    m_iHeight = 0;
    m_nUnpackAlignment = 4;
    m_nTextureWidth = 0;
    m_nTextureHeight = 0;
    m_pPixels = nullptr;
    m_iInternalFormat.SetItemNames("GL_RGBA;GL_RGB;GL_COMPRESSED_RGBA_PVRTC_2BPPV1_IMG;GL_COMPRESSED_RGBA_PVRTC_4BPPV1_IMG;GL_ETC1_RGB8_OES");
    int formats[5] = { 0x1908, 0x1907, 0x8c03, 0x8c02, 0x8d64 };
    m_iInternalFormat.SetItemValues(formats[0], formats[1], formats[2], formats[3], formats[4]);
    m_iInternalFormat = 0x1908;
    m_iTextureFormat.SetItemNames("GL_UNSIGNED_SHORT_5_6_5;GL_UNSIGNED_SHORT_5_5_5_1;GL_UNSIGNED_BYTE;GL_UNSIGNED_SHORT_4_4_4_4");
    int types[4] = { 0x8363, 0x8034, 0x1401, 0x8033 };
    m_iTextureFormat.SetItemValues(types[0], types[1], types[2], types[3]);
    m_iTextureFormat = 0x1401;
    m_bCompressed.SetYesNo();
    m_bCompressed = 0;
    m_nMagFiltering = 1;
    m_nMinFiltering = 0;
    m_bAutoMipmaps = true;
    m_bSerializePixelData = false;
    m_iWrapping.SetItemNames("Repeat;Clamp");
    int wrapping[2] = { 0, 1 };
    m_iWrapping.SetItemValues(wrapping[0], wrapping[1]);
    m_iWrapping = 0;
    DoAddProperties();
}

// 0x388c6c: filled with the colour; the data size is set by Fill
ImageData::ImageData(const int &width, const int &height, const Color &color)
{
    SetUp();
    m_iWidth = width;
    m_iHeight = height;
    m_nUnpackAlignment = 4;     // left unset by the game for this constructor
    m_nTextureWidth = 0;
    m_nTextureHeight = 0;
    m_pPixels = nullptr;
    m_iInternalFormat.SetItemNames("GL_RGBA;GL_RGB;GL_COMPRESSED_RGBA_PVRTC_2BPPV1_IMG;GL_COMPRESSED_RGBA_PVRTC_4BPPV1_IMG;GL_ETC1_RGB8_OES");
    int formats[5] = { 0x1908, 0x1907, 0x8c03, 0x8c02, 0x8d64 };
    m_iInternalFormat.SetItemValues(formats[0], formats[1], formats[2], formats[3], formats[4]);
    m_iInternalFormat = 0x1908;
    m_iTextureFormat.SetItemNames("GL_UNSIGNED_SHORT_5_6_5;GL_UNSIGNED_SHORT_5_5_5_1;GL_UNSIGNED_BYTE;GL_UNSIGNED_SHORT_4_4_4_4");
    int types[4] = { 0x8363, 0x8034, 0x1401, 0x8033 };
    m_iTextureFormat.SetItemValues(types[0], types[1], types[2], types[3]);
    m_iTextureFormat = 0x1401;
    m_bCompressed.SetYesNo();
    m_bCompressed = 0;
    m_nMagFiltering = 1;
    m_nMinFiltering = 0;
    m_bAutoMipmaps = true;
    m_bSerializePixelData = false;
    m_iWrapping.SetItemNames("Repeat;Clamp");
    int wrapping[2] = { 0, 1 };
    m_iWrapping.SetItemValues(wrapping[0], wrapping[1]);
    m_iWrapping = 0;
    DoAddProperties();
    Fill(color);
}

// 0x381188
ImageData::~ImageData()
{
    if (m_pPixels != nullptr) {
        delete[] m_pPixels;     // the game frees its new[] buffers with operator delete
        m_pPixels = nullptr;
    }
    for (int i = 0; i < m_Mipmaps.m_nCount; i++) {
        if (m_Mipmaps[i] != nullptr)
            delete[] m_Mipmaps[i];
    }
    m_Mipmaps.Clear();
}

// 0x388c28
void *ImageData::InstantiateClass()
{
    return new ImageData();
}

// 0x2b3068
ClassDesc *ImageData::GetCD()
{
    return CD;
}

// 0x360ec8
bool ImageData::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358130
bool ImageData::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x386630
void ImageData::DoAddProperties()
{
    ResourceData::DoAddProperties();
    m_iWidth.SetReadOnly(true);
    AddProperty("Width", "m_iWidth", &m_iWidth);
    m_iHeight.SetReadOnly(true);
    AddProperty("Height", "m_iHeight", &m_iHeight);
    AddProperty("Format", "m_iTextureFormat", &m_iTextureFormat);
    AddProperty("Internal format", "m_iInternalFormat", &m_iInternalFormat);
    AddProperty("Has alpha", "m_bHasAlpha", &m_bHasAlpha);
    m_iDataSize.SetReadOnly(true);
    AddProperty("Size", "m_iDataSize", &m_iDataSize);
    AddProperty("Compressed", "m_bCompressed", &m_bCompressed);
    AddProperty("Mipmaps", "m_bAutoMipmaps", &m_bAutoMipmaps);
    AddProperty("Filtering", "m_nMagFiltering", &m_nMagFiltering);
    AddProperty("Min Filtering", "m_nMinFiltering", &m_nMinFiltering);
    AddProperty("Wrapping", "m_iWrapping", &m_iWrapping);
    AddProperty("Serialize pixel data", "m_bSerializePixelData", &m_bSerializePixelData);
    m_pSerializedPixels.SetVisible(false);
    AddProperty("Serialized pixels", "m_pSerializedPixels", &m_pSerializedPixels);
}

// 0x35f954: the properties, the texture size and a copy of the pixels (the size property's worth)
Reflection::nwObject *ImageData::Clone()
{
    ImageData *copy = (ImageData *)nwObject::Clone();
    copy->m_nTextureWidth = m_nTextureWidth;
    copy->m_nTextureHeight = m_nTextureHeight;
    unsigned char *pixels = new unsigned char[(int)m_iDataSize];
    copy->m_pPixels = pixels;
    memcpy(pixels, m_pPixels, (size_t)(int)m_iDataSize);
    return copy;
}

// 0x2f2014: the pixels stand in for "Serialized pixels" when "Serialize pixel data" is on
bool ImageData::OnSerializingProperty(Stream *stream, Reflection::nw_property *property)
{
    if (property == &m_pSerializedPixels && m_bSerializePixelData.m_iValue != 0) {
        stream->WriteBuffer(m_pPixels, (int)m_iDataSize);
        return true;
    }
    return false;
}

// 0x2f207c
bool ImageData::OnDeserializingProperty(Stream *stream, Reflection::nw_property *property)
{
    if (property == &m_pSerializedPixels && m_bSerializePixelData.m_iValue != 0) {
        if (m_pPixels != nullptr) {
            delete[] m_pPixels;
            m_pPixels = nullptr;
        }
        unsigned char *pixels = new unsigned char[(int)m_iDataSize];
        m_pPixels = pixels;
        stream->ReadBuffer(pixels, (int)m_iDataSize);
        return true;
    }
    return false;
}

// 0x2f9c80: the smallest power of 2 at least the size (1 for 0 or less)
int ImageData::NormalizeImageDimension(const int &size)
{
    int dimension = 1;
    while (dimension < size)
        dimension <<= 1;
    return dimension;
}

// 0x2f9da0: frees ResourceData's buffer, not the pixels
void ImageData::ClearTexDataWithoutTextureDestroy()
{
    if (m_pData != nullptr)
        delete[] m_pData;
    m_pData = nullptr;
}

// 0x2f9e70: whether any pixel's fourth byte is not 255 (false with no pixels)
bool ImageData::HasAlpha()
{
    if (m_pPixels == nullptr)
        return false;
    for (int y = 0; y < (int)m_iHeight; y++) {
        for (int x = 0; x < (int)m_iWidth; x++) {
            if (m_pPixels[(x + y * (int)m_iWidth) * 4 + 3] != 0xff)
                return true;
        }
    }
    return false;
}

// 0x2f96fc: transparent black outside the image; for a GL_ALPHA image, white with the byte as alpha
Color ImageData::GetPixel(const int &x, const int &y)
{
    if (m_pPixels == nullptr || x < 0 || y < 0 || m_iWidth.m_iValue <= x || m_iHeight.m_iValue <= y) {
        unsigned char zero = 0;
        return Color(zero, zero, zero, zero);
    }
    if ((int)m_iInternalFormat != 0x1906)
        return Color(m_pPixels + (x + y * (int)m_iWidth) * 4);
    unsigned char full = 255;
    return Color(full, full, full, m_pPixels[x + y * (int)m_iWidth]);
}

// 0x2f9994: by the fractional parts of u and v, clamped into the image
Color ImageData::GetPixelf(const float &u, const float &v)
{
    float fu = u, fv = v;
    float x = (fu - std::floor(fu)) * (float)(int)m_iWidth;
    float y = (fv - std::floor(fv)) * (float)(int)m_iHeight;
    if ((float)(int)m_iWidth <= x)
        x = (float)(int)m_iWidth - 1.0f;
    if ((float)(int)m_iHeight <= y)
        y = (float)(int)m_iHeight - 1.0f;
    if (x < 0.0f)
        x = 0.0f;
    if (y < 0.0f)
        y = 0.0f;
    int ix = (int)x, iy = (int)y;
    return GetPixel(ix, iy);
}

// 0x2f9a98: channel -1 writes all four bytes, 0 to 3 one; a GL_ALPHA image takes the alpha
void ImageData::SetPixel(const int &x, const int &y, Color &color, int channel)
{
    if (m_pPixels == nullptr || x < 0 || y < 0 || m_iWidth.m_iValue <= x || m_iHeight.m_iValue <= y)
        return;
    if ((int)m_iInternalFormat == 0x1906)
        m_pPixels[x + y * (int)m_iWidth] = color.a;
    else if (channel == -1)
        memcpy(m_pPixels + (x + y * (int)m_iWidth) * 4, &color, 4);
    else
        m_pPixels[channel + (x + y * (int)m_iWidth) * 4] = ((unsigned char *)color)[channel];
}

// 0x2f9b78
void ImageData::SetPixelf(const float &u, const float &v, Color &color, int channel)
{
    float fu = u, fv = v;
    float x = (fu - std::floor(fu)) * (float)(int)m_iWidth;
    float y = (fv - std::floor(fv)) * (float)(int)m_iHeight;
    if ((float)(int)m_iWidth <= x)
        x = (float)(int)m_iWidth - 1.0f;
    if ((float)(int)m_iHeight <= y)
        y = (float)(int)m_iHeight - 1.0f;
    if (x < 0.0f)
        x = 0.0f;
    if (y < 0.0f)
        y = 0.0f;
    int ix = (int)x, iy = (int)y;
    SetPixel(ix, iy, color, channel);
}

// 0x3a37d4
void ImageData::GetRowPixels(const int &row, Array<Color> &pixels)
{
    pixels.Resize((unsigned int)(int)m_iWidth);
    Color *out = nullptr;
    if (pixels.m_nCount != 0)
        out = &pixels[0];
    memcpy((void *)out, m_pPixels + row * (int)m_iWidth * 4, (size_t)((int)m_iWidth << 2));
}

// 0x2f9c9c: no bounds checks
void ImageData::SetRowPixels(const int &row, Array<Color> &pixels)
{
    Color *in = nullptr;
    if (pixels.m_nCount != 0)
        in = &pixels[0];
    memcpy(m_pPixels + row * (int)m_iWidth * 4, in, (size_t)((int)m_iWidth << 2));
}

// 0x3a3864
void ImageData::GetColumnPixels(const int &column, Array<Color> &pixels)
{
    pixels.Resize((unsigned int)(int)m_iHeight);
    for (int y = 0; y < (int)m_iHeight; y++)
        memcpy((void *)&pixels.m_Items[y], m_pPixels + (column + y * (int)m_iWidth) * 4, 4);
}

// 0x2f9d0c: no bounds checks
void ImageData::SetColumnPixels(const int &column, Array<Color> &pixels)
{
    for (int y = 0; y < (int)m_iHeight; y++)
        memcpy(m_pPixels + (column + y * (int)m_iWidth) * 4, (unsigned char *)pixels.m_Items[y], 4);
}

// 0x2f9f18: only between images of the same size; channel -1 copies everything, 0 to 3 one channel pixel by pixel
void ImageData::CopyPixels(ImageData *source, int channel)
{
    if ((int)source->m_iWidth != (int)m_iWidth || (int)source->m_iHeight != (int)m_iHeight ||
        (int)source->m_iDataSize != (int)m_iDataSize) {
        _nwKrnOutPrintfI("%s", "Textures are not the same size.\n");
        return;
    }
    if (m_pPixels == nullptr)
        m_pPixels = new unsigned char[(int)m_iDataSize];
    if (channel == -1) {
        memcpy(m_pPixels, source->m_pPixels, (size_t)(int)m_iDataSize);
        return;
    }
    for (int y = 0; y < (int)m_iHeight; y++) {
        for (int x = 0; x < (int)m_iWidth; x++) {
            Color color = source->GetPixel(x, y);
            SetPixel(x, y, color, channel);
        }
    }
}

// 0x30e094: makes the pixels (4 bytes each) when there are none
void ImageData::Fill(const Color &color)
{
    if (m_pPixels == nullptr) {
        m_iDataSize = (int)m_iWidth * (int)m_iHeight * 4;
        m_pPixels = new unsigned char[(int)m_iDataSize];
    }
    for (int i = 0; i < (int)m_iWidth * (int)m_iHeight; i++)
        memcpy(m_pPixels + i * 4, &color, 4);
    MarkAsChanged();
}

// 0x30e150: compares 3 bytes when the alpha is ignored, else 4
void ImageData::ReplaceColor(const Color &from, const Color &to, bool ignoreAlpha)
{
    if (m_pPixels == nullptr)
        return;
    size_t bytes = ignoreAlpha ? 3 : 4;
    for (int i = 0; i < (int)m_iWidth * (int)m_iHeight; i++) {
        unsigned char *pixel = m_pPixels + i * 4;
        if (memcmp(pixel, &from, bytes) == 0)
            memcpy(pixel, &to, bytes);
    }
    MarkAsChanged();
}

// ======================================================================== ImageImporter

// 0x35ef2c
ImageImporter::~ImageImporter()
{
}

// 0x35cef0
void *ImageImporter::InstantiateClass()
{
    return new ImageImporter();
}

// 0x2b3078
ClassDesc *ImageImporter::GetCD()
{
    return CD;
}

// 0x360f04
bool ImageImporter::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3583b8
bool ImageImporter::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b8408
bool ImageImporter::CanHandleType(const int &type)
{
    return type == 1;
}

// 0x2f938c: asks the renderer, when there is one
void ImageImporter::Init()
{
    if (Rendering::Renderer::m_pKernelModuleInst != nullptr)
        m_bETC1Support = Rendering::Renderer::m_pKernelModuleInst->IsETC1Supported();
    if (!m_bETC1Support)
        _nwKrnOutPrintfI("ImageImporter::Init This device doesn't support etc1 hardware %s\n", "decompressing software");
    else
        _nwKrnOutPrintfI("ImageImporter::Init This device supports etc1 hardware %s\n", "");
}

// The header of the engine's own format: "NW11GRINIMAGE", then the width and height (0x24 bytes)
struct NativeImageHeader
{
    char m_Signature[16];
    int m_nWidth;
    int m_nHeight;
    int m_nUnused1;
    int m_nUnused2;
    unsigned char m_nUnused3;
    unsigned char m_Padding[3];
};

static void InitNativeHeader(NativeImageHeader &header)
{
    memset(&header, 0, sizeof(header));
    memcpy(header.m_Signature, "NW11GRINIMAGE", 13);
}

// 0x2f9290: the header buffer holds the signature before the read, so a stream too short to fill it passes as native
bool ImageImporter::IsNativeFormat(Stream *stream)
{
    NativeImageHeader header;
    InitNativeHeader(header);
    stream->ReadBuffer(&header, 0x24);
    bool native = memcmp(header.m_Signature, "NW11GRINIMAGE", 13) == 0;
    stream->Close();
    stream->Open(Stream::OPEN_READ);
    return native;
}

// 0x2f93f8: "PVR!" at 0x2c of the 0x34-byte header
bool ImageImporter::IsPVRFormat(Stream *stream)
{
    unsigned char header[0x34] = {};
    stream->ReadBuffer(header, 0x34);
    bool pvr = memcmp(header + 0x2c, "PVR!", 4) == 0;
    stream->Close();
    stream->Open(Stream::OPEN_READ);
    return pvr;
}

// 0x2f948c: "PKM "
bool ImageImporter::IsETC1Format(Stream *stream)
{
    unsigned char header[0x10] = {};
    stream->ReadBuffer(header, 0x10);
    bool etc1 = memcmp(header, "PKM ", 4) == 0;
    stream->Close();
    stream->Open(Stream::OPEN_READ);
    return etc1;
}

// 0x2f9520
bool ImageImporter::IsPNGFormat(Stream *stream)
{
    unsigned char header[8] = {};
    stream->ReadBuffer(header, 8);
    bool png = IsFilePNG(header);
    stream->Close();
    stream->Open(Stream::OPEN_READ);
    return png;
}

// 0x2f95b4: FF D8 and "JFIF" or "Exif" at 6, in a stream over 133 bytes. The game prints the header as text without
// ending it; here it ends after the 16 bytes. The stream is reopened and sought to its start.
bool ImageImporter::IsJPGFormat(Stream *stream)
{
    bool jpg = false;
    char header[17] = {};
    stream->ReadBuffer(header, 0x10);
    _nwKrnOutPrintfI("ImageImporter::IsJPGFormat --> Header jpg %d , %s\n", 0x10, header);
    if (0x85 < stream->Size() && header[0] == (char)0xff && header[1] == (char)0xd8) {
        jpg = true;
        if (memcmp(header + 6, "JFIF", 4) != 0)
            jpg = memcmp(header + 6, "Exif", 4) == 0;
    }
    stream->Close();
    stream->Open(Stream::OPEN_READ);
    stream->Seek(Stream::SEEK_POS_BEGIN, 0);
    if (jpg)
        _nwKrnOutPrintfI("ImageImporter::IsJPGFormat --> %s is jpg\n", " ");
    return jpg;
}

// 0x322940: PVR version 2 (header 0x34 bytes: height at 4, width at 8, pixel type in the flags at 0x10, data size at 0x14)
bool ImageImporter::ImportPVR(Stream *stream, ImageData *image)
{
    unsigned char header[0x34];
    stream->ReadBuffer(header, 0x34);
    int height, width, size;
    memcpy(&height, header + 4, 4);
    memcpy(&width, header + 8, 4);
    memcpy(&size, header + 0x14, 4);
    unsigned char type = header[0x10];
    image->m_iWidth = width;
    image->m_iHeight = height;
    int dimension = (int)image->m_iWidth;
    image->m_nTextureWidth = ImageData::NormalizeImageDimension(dimension);
    dimension = (int)image->m_iHeight;
    image->m_nTextureHeight = ImageData::NormalizeImageDimension(dimension);
    int format;
    if (type == 0x10) {
        image->m_iTextureFormat = 0x8033;
        format = 0x1908;
    } else if (type == 0x11) {
        image->m_iTextureFormat = 0x8034;
        format = 0x1908;
    } else if (type == 0x13) {
        image->m_iTextureFormat = 0x8363;
        format = 0x1908;
    } else if (type == 0x18) {
        image->m_iTextureFormat = 0x8033;
        format = 0x8c03;
    } else if (type == 0x19) {
        image->m_iTextureFormat = 0x8033;
        format = 0x8c02;
    } else {
        image->m_iTextureFormat = 0x1401;
        format = 0x1908;
    }
    image->m_iInternalFormat = format;
    if (image->m_pPixels != nullptr) {
        delete[] image->m_pPixels;
        image->m_pPixels = nullptr;
    }
    image->m_iDataSize = size;
    unsigned char *pixels = new unsigned char[(int)image->m_iDataSize];
    image->m_pPixels = pixels;
    stream->ReadBuffer(pixels, (int)image->m_iDataSize);
    return true;
}

// 0x322ac8: a PKM file (16-byte header, big-endian sizes). With hardware support the data is kept as it is; otherwise
// it is decoded to RGB, but the format is then given as GL_RGBA and the size stays the compressed size, as in the game.
// The original size in the header is read and then replaced by the padded size, so the image is never cropped to it.
bool ImageImporter::ImportETC1(Stream *stream, ImageData *image)
{
    unsigned char header[0x10];
    stream->ReadBuffer(header, 0x10);
    unsigned short type, paddedWidth, paddedHeight, originalWidth, originalHeight;
    unsigned short raw;
    memcpy(&raw, header + 6, 2);
    read_big_endian_2byte_word(&type, raw);
    if (type != 0) {
        _nwKrnOutPrintfI("\n\n%s\n", " The file does not contain a ETC1_RGB_NO_MIPMAPS texture");
        return false;
    }
    memcpy(&raw, header + 8, 2);
    read_big_endian_2byte_word(&paddedWidth, raw);
    memcpy(&raw, header + 10, 2);
    read_big_endian_2byte_word(&paddedHeight, raw);
    image->m_iWidth = (int)paddedWidth;
    image->m_iHeight = (int)paddedHeight;
    memcpy(&raw, header + 12, 2);
    read_big_endian_2byte_word(&originalWidth, raw);
    memcpy(&raw, header + 14, 2);
    read_big_endian_2byte_word(&originalHeight, raw);
    originalWidth = (unsigned short)(int)image->m_iWidth;
    originalHeight = (unsigned short)(int)image->m_iHeight;
    int dimension = originalWidth;
    image->m_nTextureWidth = ImageData::NormalizeImageDimension(dimension);
    dimension = originalHeight;
    image->m_nTextureHeight = ImageData::NormalizeImageDimension(dimension);
    image->m_iDataSize = stream->Size() - 0x10;
    unsigned char *data = new unsigned char[(int)image->m_iDataSize];
    stream->ReadBuffer(data, (int)image->m_iDataSize);
    if (m_bETC1Support) {
        image->m_iInternalFormat = 0x8d64;
        image->m_bCompressed = 1;
        image->m_pPixels = data;
        image->m_bAutoMipmaps = false;
        image->m_iWidth = (int)originalWidth;
        image->m_iHeight = (int)originalHeight;
        return true;
    }
    unsigned char *pixels = new unsigned char[(int)image->m_iWidth * 3 * (int)image->m_iHeight];
    int offset = 0;
    for (int by = 0; by < (int)image->m_iHeight / 4; by++) {
        for (int bx = 0; bx < (int)image->m_iWidth / 4; bx++) {
            unsigned int block1, block2;
            read_big_endian_4byte_word(&block1, (unsigned int)data[offset + 3] + (unsigned int)data[offset] * 0x1000000 +
                                                    (unsigned int)data[offset + 1] * 0x10000 + (unsigned int)data[offset + 2] * 0x100);
            int second = offset + 4;
            offset += 8;
            read_big_endian_4byte_word(&block2, (unsigned int)data[second + 3] + (unsigned int)data[second] * 0x1000000 +
                                                    (unsigned int)data[second + 1] * 0x10000 + (unsigned int)data[second + 2] * 0x100);
            decompressBlockDiffFlip(block1, block2, pixels, (int)image->m_iWidth, (int)image->m_iHeight, bx << 2, by << 2);
        }
    }
    delete[] data;
    if ((unsigned int)(int)image->m_iWidth != originalWidth || (unsigned int)(int)image->m_iHeight != originalHeight) {
        unsigned char *cropped = new unsigned char[(int)((unsigned int)originalWidth * 3 * (unsigned int)originalHeight)];
        for (int row = 0; row < (int)(unsigned int)originalHeight; row++)
            memcpy(cropped + (int)(row * (unsigned int)originalWidth * 3), pixels + row * (int)image->m_iWidth * 3,
                   (size_t)(int)((unsigned int)originalWidth * 3));
        delete[] pixels;
        pixels = cropped;
    }
    image->m_iWidth = (int)originalWidth;
    image->m_iHeight = (int)originalHeight;
    image->m_pPixels = pixels;
    image->m_bCompressed = 0;
    image->m_iTextureFormat = 0x1401;
    image->m_iInternalFormat = 0x1908;
    _nwKrnOutPrintfI("\n%s\n", "ETC not supported by this device!!! Texture loaded software");
    return true;
}

// 0x322ecc: RGBA, or RGB packed in place when the file has no alpha (the size stays the RGBA size). A failed read
// leaves the file buffer allocated, as in the game.
bool ImageImporter::ImportPNG(Stream *stream, ImageData *image)
{
    unsigned int size = (unsigned int)stream->Size();
    unsigned char *file = (unsigned char *)malloc(size);
    if (stream->ReadBuffer(file, (int)size) == 0) {
        _nwKrnOutPrintfI("Import PNG: %s\n", "not ok");
        return false;
    }
    unsigned char *pixels = nullptr;
    unsigned int width = 0, height = 0, bytes = 0;
    bool alpha = false;
    if (!DecompressPNG(file, size, &pixels, &bytes, &width, &height, &alpha)) {
        _nwKrnOutPrintfI("Decompress PNG: %s\n", "not ok");
        free(file);
        return false;
    }
    free(file);
    image->m_iDataSize = (int)bytes;
    image->m_iWidth = (int)width;
    image->m_iHeight = (int)height;
    int dimension = (int)image->m_iWidth;
    image->m_nTextureWidth = ImageData::NormalizeImageDimension(dimension);
    dimension = (int)image->m_iHeight;
    image->m_nTextureHeight = ImageData::NormalizeImageDimension(dimension);
    image->m_iTextureFormat = 0x1401;
    image->m_nUnpackAlignment = 1;
    if (!alpha) {
        for (int i = 0; i < (int)(height * width); i++) {
            pixels[i * 3] = pixels[i * 4];
            pixels[i * 3 + 1] = pixels[i * 4 + 1];
            pixels[i * 3 + 2] = pixels[i * 4 + 2];
        }
        image->m_iInternalFormat = 0x1907;
    } else {
        image->m_iInternalFormat = 0x1908;
    }
    if (image->m_pPixels != nullptr)
        delete[] image->m_pPixels;
    image->m_pPixels = pixels;
    return true;
}

// 0x3230a8: RGB, rows from the bottom up; colour and gray files only (others leave the rows unset). On an error the
// stream is closed; a failed read also leaks the file buffer, as in the game.
bool ImageImporter::ImportJPG(Stream *stream, ImageData *image)
{
    jpeg_decompress_struct info;
    JPEGErrorManager error;
    info.err = jpeg_std_error(&error.m_Manager);
    error.m_Manager.error_exit = JPEGErrorExit;
    if (setjmp(error.m_Jump) == 0) {
        jpeg_create_decompress(&info);
        unsigned long size = (unsigned long)(unsigned int)stream->Size();
        void *file = malloc(size);
        if (stream->ReadBuffer(file, (int)size) != 0) {
            jpeg_mem_src(&info, file, (long)size);
            jpeg_read_header(&info, 1);
            jpeg_start_decompress(&info);
            unsigned char *pixels = new unsigned char[info.output_width * info.output_height * 3];
            unsigned int height = info.output_height;
            int count = (int)(info.output_width * info.output_height);
            JSAMPARRAY line = info.mem->alloc_sarray((j_common_ptr)&info, JPOOL_IMAGE, info.output_width * info.output_components, 1);
            unsigned int row = info.output_height;
            while (row = row - 1, info.output_scanline < info.output_height) {
                jpeg_read_scanlines(&info, line, 1);
                if (info.out_color_components == 3)
                    j_putRGBScanline(line[0], (int)info.output_width, pixels, (int)row);
                else if (info.out_color_components == 1)
                    j_putGrayScanlineToRGB(line[0], (int)info.output_width, pixels, (int)row);
            }
            int width = (int)info.output_width;
            jpeg_finish_decompress(&info);
            jpeg_destroy_decompress(&info);
            free(file);
            image->m_iDataSize = count * 3;
            image->m_iWidth = width;
            image->m_iHeight = (int)height;
            int dimension = (int)image->m_iWidth;
            image->m_nTextureWidth = ImageData::NormalizeImageDimension(dimension);
            dimension = (int)image->m_iHeight;
            image->m_nTextureHeight = ImageData::NormalizeImageDimension(dimension);
            image->m_iTextureFormat = 0x1401;
            image->m_iInternalFormat = 0x1907;
            image->m_nUnpackAlignment = 1;
            if (image->m_pPixels != nullptr)
                delete[] image->m_pPixels;
            image->m_pPixels = pixels;
            return true;
        }
    }
    jpeg_destroy_decompress(&info);
    stream->Close();
    return false;
}

// 0x2f9288: not written in the game
bool ImageImporter::ExportPNG(Stream *, Resources::ResourceData *)
{
    return false;
}

// 0x2f1eb0: in the engine's own format; false for an empty image or a stream that will not open for writing
bool ImageImporter::Export(Stream *stream, Resources::ResourceData *data)
{
    ImageData *image = (ImageData *)data;
    if ((int)image->m_iWidth == 0 || (int)image->m_iHeight == 0 || image->m_pPixels == nullptr)
        return false;
    if (!stream->Open(Stream::OPEN_WRITE))
        return false;
    NativeImageHeader header;
    InitNativeHeader(header);
    header.m_nWidth = (int)image->m_iWidth;
    header.m_nHeight = (int)image->m_iHeight;
    stream->WriteBuffer(&header, 0x24);
    stream->WriteBuffer(image->m_pPixels, (int)image->m_iWidth * (int)image->m_iHeight * 4);
    stream->Close();
    return true;
}

// 0x3d0ac4: by the file's contents (native, PVR, ETC1, PNG, JPEG, then a ".jpg" name), then the texture settings from
// header.bin (quality 1: 2 mipmaps, 3 filtering, 4 min filtering). Last comes the game's mipmap search through the
// resource scheme, which the game never fills, so it finds nothing.
bool ImageImporter::Import(Stream *stream, Resources::ResourceData **data, const IO::FileDescriptor &file)
{
    if (stream == nullptr || !stream->Open(Stream::OPEN_READ))
        return false;
    if (*data == nullptr)
        *data = new ImageData();
    ImageData *image = (ImageData *)*data;
    bool result;
    if (IsNativeFormat(stream)) {
        NativeImageHeader header;
        InitNativeHeader(header);
        stream->ReadBuffer(&header, 0x24);
        image->m_iWidth = header.m_nWidth;
        image->m_iHeight = header.m_nHeight;
        int dimension = (int)image->m_iWidth;
        image->m_nTextureWidth = ImageData::NormalizeImageDimension(dimension);
        dimension = (int)image->m_iHeight;
        image->m_nTextureHeight = ImageData::NormalizeImageDimension(dimension);
        image->m_iTextureFormat = 0x1401;
        image->m_iInternalFormat = 0x1908;
        if (image->m_pPixels != nullptr) {
            delete[] image->m_pPixels;
            image->m_pPixels = nullptr;
        }
        result = true;
        int bytes = (int)image->m_iWidth * (int)image->m_iHeight * 4;
        unsigned char *pixels = new unsigned char[bytes];
        image->m_pPixels = pixels;
        stream->ReadBuffer(pixels, bytes);
    } else if (IsPVRFormat(stream)) {
        result = ImportPVR(stream, image);
    } else if (IsETC1Format(stream)) {
        result = ImportETC1(stream, image);
    } else if (IsPNGFormat(stream)) {
        result = ImportPNG(stream, image);
    } else if (IsJPGFormat(stream) || IO::Paths::GetExtension(file.m_sFileName).Equals("jpg")) {
        _nwKrnOutPrintfI("Import data: %s\n", "JPG");
        result = ImportJPG(stream, image);
    } else {
        _nwKrnOutPrintfI("ImageImporter::Import() -> Cannot find importer for file: %s\n", image->m_FileDescriptor.m_sFileName.c_str());
        result = false;
    }

    Resources::ResourceManager *manager = Resources::ResourceManager::m_pKernelModuleInst;
    if (manager == nullptr)
        return result;
    String fullPath = file.GetFullPath();
    int *value = (int *)manager->GetResourceProperty(fullPath, 1, 2);
    if (value != nullptr)
        image->m_bAutoMipmaps = *value != 0;
    value = (int *)manager->GetResourceProperty(fullPath, 1, 3);
    if (value != nullptr)
        image->m_nMagFiltering = *value;
    value = (int *)manager->GetResourceProperty(fullPath, 1, 4);
    if (value != nullptr)
        image->m_nMinFiltering = *value;
    stream->Close();

    // The mipmap search: for a resource of the scheme with this file, the square files of the same quality, smallest
    // last, become the mipmaps of a new image that is never used
    IO::FileSystem *files = manager->GetFileSystem();
    ImageData *mipmapped = nullptr;
    Array<IO::FileDescriptor *> found;
    Array<int> sizes, order;
    for (int e = 0; e < files->m_ResourceScheme.m_nCount; e++) {
        IO::ResourceEntry &entry = files->m_ResourceScheme[e];
        int count = entry.m_Files.m_nCount;
        if (count < 2)
            continue;
        int match = 0;
        while (!(image->m_FileDescriptor.m_sFileName == entry.m_Files[match].m_sPath)) {
            match++;
            if (count <= match)
                break;
        }
        if (count <= match)
            continue;
        int quality = entry.m_Files[match].m_nQuality;
        for (int f = 0; f < count; f++) {
            IO::ResourceFile &candidate = entry.m_Files[f];
            if (candidate.m_nQuality != quality)
                continue;
            IO::FileType_t type = IO::FILE_TYPE_IMAGE;
            IO::FileDescriptor *descriptor = new IO::FileDescriptor(candidate.m_sPath, type);
            NamcoWorksApi::Streams::FileStream *candidateStream = files->OpenFile(*descriptor, true);
            bool kept = false;
            if (candidateStream != nullptr) {
                Resources::ResourceData *loaded = nullptr;
                if (Import(candidateStream, &loaded, *descriptor)) {
                    ImageData *loadedImage = (ImageData *)loaded;
                    if ((int)loadedImage->m_iWidth == (int)loadedImage->m_iHeight) {
                        found.Add(descriptor);
                        int width = (int)loadedImage->m_iWidth;
                        sizes.Add(width);
                        width = (int)loadedImage->m_iWidth;
                        order.Add(width);
                        kept = true;
                    }
                    if (loaded != nullptr)
                        delete loaded;
                }
                delete candidateStream;
            }
            if (!kept)
                delete descriptor;
        }
        // Repeated sizes are dropped (the entry after a dropped one is not compared)
        for (int i = 0; i < sizes.m_nCount - 1;) {
            int first = i;
            i++;
            for (int j = i; j < sizes.m_nCount; j++) {
                if (sizes[first] == sizes[j]) {
                    sizes.RemoveAt(j, 1);
                    order.RemoveAt(j, 1);
                    delete found[j];
                    found.RemoveAt(j, 1);
                }
            }
        }
        // The game's ordering: files swapped where one list's size meets the other's
        for (int i = 0; i < order.m_nCount; i++) {
            for (int j = 0; j < order.m_nCount; j++) {
                if (j != i && sizes[i] == order[j]) {
                    IO::FileDescriptor *swap = found[i];
                    found[i] = found[j];
                    found[j] = swap;
                    int size = order[i];
                    order[i] = order[j];
                    order[j] = size;
                }
            }
        }
        if (0 < found.m_nCount) {
            if (mipmapped != nullptr) {
                delete mipmapped;
                mipmapped = nullptr;
            }
            NamcoWorksApi::Streams::FileStream *firstStream = files->OpenFile(*found[0], true);
            Resources::ResourceData *loaded = nullptr;
            Import(firstStream, &loaded, *found[0]);
            mipmapped = (ImageData *)loaded;
            if (firstStream != nullptr)
                delete firstStream;
            int levels = 0;
            for (int size = (int)mipmapped->m_iWidth; 1 < size; size >>= 1)
                levels++;
            int previous = (int)mipmapped->m_iWidth;
            if ((unsigned long long)mipmapped->m_Mipmaps.m_Items.size() < (unsigned long long)(long long)levels)
                mipmapped->m_Mipmaps.m_Items.resize((size_t)levels, nullptr);
            mipmapped->m_Mipmaps.m_nCount = levels;
            for (int i = 0; i < mipmapped->m_Mipmaps.m_nCount; i++)
                mipmapped->m_Mipmaps[i] = nullptr;
            for (int i = 1; i < found.m_nCount; i++) {
                NamcoWorksApi::Streams::FileStream *levelStream = files->OpenFile(*found[i], true);
                Resources::ResourceData *level = nullptr;
                Import(levelStream, &level, *found[i]);
                int width = (int)((ImageData *)level)->m_iWidth;
                if (width == previous / 2) {
                    size_t bytes = (size_t)(width * width * 4);
                    mipmapped->m_Mipmaps.m_Items[i - 1] = new unsigned char[bytes];
                    memcpy(mipmapped->m_Mipmaps.m_Items[i - 1], ((ImageData *)level)->m_pPixels, bytes);
                    previous = width;
                }
                if (level != nullptr)
                    delete level;
                if (levelStream != nullptr)
                    delete levelStream;
            }
            for (int i = 0; i < found.m_nCount; i++) {
                if (found[i] != nullptr)
                    delete found[i];
            }
            found.Clear();
        }
    }
    return result;
}

} } }
