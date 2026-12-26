// NamcoWorks::Grin::Layers::ImageLayer, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "Platform/Log.h"
#include <climits>

namespace NamcoWorks { namespace Grin { namespace Layers {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using System::Importers::ImageData;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;
using System::Rendering::Renderer;
using System::Resources::ResourceItem;
using System::Resources::ResourceManager;

ClassDesc *ImageLayer::CD;

// fcvtzs: saturating, NaN to 0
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

// 0x395c38
ImageLayer::ImageLayer()
{
    m_pImage = nullptr;
    m_color = Color(Color::WHITE);
    m_iSourcePosX = 0;
    m_iSourcePosY = 0;
    m_iSourceWidth = 0;
    m_iSourceHeight = 0;
    m_color = Color(Color::WHITE);
    m_ePaintMode.SetItemNames("Scaled to fit;Scaled keeping aspect inside;Scaled keeping aspect crop;Repeated");
    int v0 = 0, v1 = 1, v2 = 2, v3 = 3;
    m_ePaintMode.SetItemValues(v0, v1, v2, v3);
    m_ePaintMode = 0;
    ImageLayer::DoAddProperties();
}

// 0x3986a8
void *ImageLayer::InstantiateClass()
{
    return new ImageLayer();
}

// 0x2b3424
ClassDesc *ImageLayer::GetCD()
{
    return CD;
}

// 0x3630e8
bool ImageLayer::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358b50
bool ImageLayer::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x38086c
ImageLayer::~ImageLayer()
{
}

// 0x32e714
String ImageLayer::GetDescription()
{
    if (m_pImage == nullptr) {
        return String("none");
    }
    return String(m_sImageName.m_sValue);
}

// 0x3913f8: a new name loads the image; a layer with no size yet takes the image's
void ImageLayer::OnPropertyChanged(nw_property *property)
{
    Layer::OnPropertyChanged(property);
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (property == &m_sImageName) {
        if (ResourceManager::m_pKernelModuleInst != nullptr) {
            System::IO::FileType_t type = (System::IO::FileType_t)1;
            System::IO::FileDescriptor file(m_sImageName.m_sValue, type);
            ResourceItem *item = resources->GetResource(file);
            if (item != nullptr) {
                m_pImage = (ImageData *)item->m_pData;
                nwRectT<int> layout = GetLayout();
                nwRectT<int> layout2 = GetLayout();
                if ((layout.right - layout.left) * (layout2.bottom - layout2.top) == 0) {
                    SetLayout(0, 0, (int)m_pImage->m_iWidth, (int)m_pImage->m_iHeight);
                }
            }
        }
        UpdateSize();
    }
}

// 0x395b58
void ImageLayer::DoAddProperties()
{
    Layer::DoAddProperties();
    AddCategory("Source");
    AddProperty("Name", "m_sImageName", &m_sImageName);
    AddProperty("PosX", "m_iSourcePosX", &m_iSourcePosX);
    AddProperty("PosY", "m_iSourcePosY", &m_iSourcePosY);
    AddProperty("Width", "m_iSourceWidth", &m_iSourceWidth);
    AddProperty("Height", "m_iSourceHeight", &m_iSourceHeight);
    AddCategory("Paint");
    AddProperty("Paint mode", "m_ePaintMode", &m_ePaintMode);
}

// 0x2b6ad0
void ImageLayer::UpdateSize()
{
}

// 0x2b6ad4
void ImageLayer::UpdateSpecific(long long)
{
}

// 0x406f58: a source size of 0 takes the image's first; with no image nothing is drawn
void ImageLayer::PaintSpecific(Renderer *renderer, const int &x, const int &y, const int &width, const int &height)
{
    if ((int)m_iSourceWidth == 0 && m_pImage != nullptr) {
        m_iSourceWidth = m_pImage->m_iWidth;
    }
    if ((int)m_iSourceHeight == 0 && m_pImage != nullptr) {
        m_iSourceHeight = m_pImage->m_iHeight;
    }
    if (m_pImage == nullptr) {
        _nwKrnOutPrintfI("Cannot draw image data '%s' for %p.\n", m_sImageName.c_str(), this);
        return;
    }
    int unit = 0;
    renderer->SetTexture(unit, m_pImage);
    unsigned int mode = (unsigned int)(int)m_ePaintMode;
    if (3 < mode) {
        return;
    }
    int w = width;
    switch (mode) {
    case 0:
        renderer->DrawTexi(x, y, w, height, (int)m_iSourcePosX, (int)m_iSourcePosY, (int)m_iSourceWidth,
                           (int)m_iSourceHeight, 0, 0);
        return;
    case 1:
    case 2: {
        // the smaller scale keeps the image inside, the larger one crops it; a NaN takes the height's
        float scaleX = (float)w / (float)(int)m_iSourceWidth;
        float scaleY = (float)height / (float)(int)m_iSourceHeight;
        bool byHeight = mode == 1 ? !(scaleX < scaleY) : !(scaleX > scaleY);
        float scale = byHeight ? (float)height / (float)(int)m_iSourceHeight : (float)width / (float)(int)m_iSourceWidth;
        int drawWidth = ToInt(scale * (float)(int)m_iSourceWidth);
        int drawHeight = ToInt(scale * (float)(int)m_iSourceHeight);
        if (mode == 1) {
            int drawX = (width - drawWidth) / 2 + x;
            int drawY = (height - drawHeight) / 2 + y;
            renderer->DrawTexi(drawX, drawY, drawWidth, drawHeight, (int)m_iSourcePosX, (int)m_iSourcePosY,
                               (int)m_iSourceWidth, (int)m_iSourceHeight, 0, 0);
            return;
        }
        renderer->PushClipState();
        renderer->SetClip(x, y, width, height, false);
        renderer->DrawTexi((width - drawWidth) / 2 + x, (height - drawHeight) / 2 + y, drawWidth, drawHeight,
                           (int)m_iSourcePosX, (int)m_iSourcePosY, (int)m_iSourceWidth, (int)m_iSourceHeight, 0, 0);
        renderer->PopClipState();
        return;
    }
    default: {
        int columns = 0;
        if ((int)m_iSourceWidth != 0) {
            columns = w / (int)m_iSourceWidth;
        }
        int rows = 0;
        if ((int)m_iSourceHeight != 0) {
            rows = height / (int)m_iSourceHeight;
        }
        renderer->PushClipState();
        renderer->SetClip(x, y, width, height, false);
        for (int i = 0; i <= columns; i++) {
            for (int j = 0; j <= rows; j++) {
                renderer->DrawTexi(x + i * (int)m_iSourceWidth, y + j * (int)m_iSourceHeight, (int)m_iSourceWidth,
                                   (int)m_iSourceHeight, (int)m_iSourcePosX, (int)m_iSourcePosY,
                                   (int)m_iSourceWidth, (int)m_iSourceHeight, 0, 0);
            }
        }
        renderer->PopClipState();
        return;
    }
    }
}

// 0x3985c8
ImageLayer *ImageLayer::CreateLayerFromImage(const char *name)
{
    ImageLayer *layer = new ImageLayer();
    layer->m_sImageName = name;
    return layer;
}

// 0x39861c
ImageLayer *ImageLayer::CreateLayerFromImageData(ImageData *image)
{
    String path = System::IO::Paths::ConcatNameWithPath(image->m_FileDescriptor.m_sLocation,
                                                        image->m_FileDescriptor.m_sFileName);
    return CreateLayerFromImage(path.c_str());
}

// 0x2dcf60: paints at the position with a size of -1 by -1
void ImageLayer::__Paint(Renderer *renderer, const int &x, const int &y)
{
    int width = -1;
    int height = -1;
    PaintSpecific(renderer, x, y, width, height);
}

// 0x2dcf94
bool ImageLayer::IsValid()
{
    return m_pImage != nullptr;
}

// 0x2dcfa4
ImageData *ImageLayer::GetImage()
{
    return m_pImage;
}

// 0x2f5418
void ImageLayer::SetTextureCoordinates(int x, int y, int width, int height)
{
    m_iSourcePosX = x;
    m_iSourcePosY = y;
    m_iSourceWidth = width;
    m_iSourceHeight = height;
}

// 0x322930
void ImageLayer::SetPaintMode(int mode)
{
    m_ePaintMode = mode;
}

// 0x32b8cc
void ImageLayer::SetImageName(const char *name)
{
    m_sImageName = name;
}

// 0x3905ec
void ImageLayer::FitToImage()
{
    ImageData *image = GetImage();
    SetSize((int)image->m_iWidth, (int)image->m_iHeight);
}

} } }
