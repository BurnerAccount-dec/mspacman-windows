// NamcoWorks::Grin::Layers::NineGridLayer, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Layers/NineGridLayer.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include <climits>
#include <cmath>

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

ClassDesc *NineGridLayer::CD;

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

// 0x3992b0
NineGridLayer::NineGridLayer()
{
    m_sImageName = "";
    m_bBorderLeftRightRepeated = false;
    m_bBorderTopBottomRepeated = false;
    m_bBackgroundRepeated = false;
    m_iLeftOffset = 0;
    m_iRightOffset = 0;
    m_iTopOffset = 0;
    m_iBottomOffset = 0;
    m_iRefferenceTextureWidth = 0;
    m_iRefferenceTextureHeight = 0;
    m_iSourcePosX = 0;
    m_iSourcePosY = 0;
    m_iSourceWidth = 0;
    m_iSourceHeight = 0;
    m_bScaleFromOnePixel = false;
    m_pImage = nullptr;
    m_fScaleX = 1.0f;
    m_fScaleY = 1.0f;
    m_color = Color(Color::WHITE);
    NineGridLayer::DoAddProperties();
}

// 0x39a1e8
void *NineGridLayer::InstantiateClass()
{
    return new NineGridLayer();
}

// 0x2b3454
ClassDesc *NineGridLayer::GetCD()
{
    return CD;
}

// 0x363034
bool NineGridLayer::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358ac0
bool NineGridLayer::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x380b94
NineGridLayer::~NineGridLayer()
{
}

// 0x32ed74
String NineGridLayer::GetDescription()
{
    if (m_sImageName.m_sValue.Length() < 1) {
        return String("none");
    }
    return String(m_sImageName.m_sValue);
}

// 0x390e20: a new name loads the image (an empty one keeps the old image)
void NineGridLayer::OnPropertyChanged(nw_property *property)
{
    Layer::OnPropertyChanged(property);
    if (property == &m_sImageName) {
        bool empty = m_sImageName.m_sValue.IsEmpty();
        ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
        if (!empty && ResourceManager::m_pKernelModuleInst != nullptr) {
            System::IO::FileType_t type = (System::IO::FileType_t)1;
            System::IO::FileDescriptor file(m_sImageName.m_sValue, type);
            ResourceItem *item = resources->GetResource(file);
            if (item != nullptr) {
                m_pImage = (ImageData *)item->m_pData;
            }
        }
    }
}

// 0x399108
void NineGridLayer::DoAddProperties()
{
    Layer::DoAddProperties();
    AddCategory("Source");
    AddProperty("Image", "m_sImageName", &m_sImageName);
    AddCategory("Frame template");
    AddProperty("Border left/right repeated", "m_bBorderLeftRightRepeated", &m_bBorderLeftRightRepeated);
    AddProperty("Border top/bottom repeated", "m_bBorderTopBottomRepeated", &m_bBorderTopBottomRepeated);
    AddProperty("Background repeated", "m_bBackgroundRepeated", &m_bBackgroundRepeated);
    AddCategory("Texture Coordinates");
    AddProperty("PosX", "m_iSourcePosX", &m_iSourcePosX);
    AddProperty("PosY", "m_iSourcePosY", &m_iSourcePosY);
    AddProperty("Width", "m_iSourceWidth", &m_iSourceWidth);
    AddProperty("Height", "m_iSourceHeight", &m_iSourceHeight);
    AddCategory("Offsets");
    AddProperty("Left Offset", "m_iLeftOffset", &m_iLeftOffset);
    AddProperty("Right Offset", "m_iRightOffset", &m_iRightOffset);
    AddProperty("Top Offset", "m_iTopOffset", &m_iTopOffset);
    AddProperty("Bottom Offset", "m_iBottomOffset", &m_iBottomOffset);
}

// 0x2b6aec
void NineGridLayer::UpdateSize()
{
}

// 0x2b6ae4
void NineGridLayer::UpdateSpecific(long long)
{
}

// 0x40748c: corners first, then the top and bottom edges, the left and right ones and the middle. The layer's own
// size is used, not the one given; with no image or no image name nothing is drawn. Scaled corners and edges are
// rounded up, the middle is not; repeated parts are not scaled.
void NineGridLayer::PaintSpecific(Renderer *renderer, const int &x, const int &y, const int &, const int &)
{
    if (m_pImage == nullptr) {
        return;
    }
    if (m_sImageName.m_sValue.IsEmpty()) {
        return;
    }
    nwRectT<int> offsets = GetOffsets(false);
    if ((int)m_iSourceWidth == 0) {
        m_iSourceWidth = m_pImage->m_iWidth;
    }
    if ((int)m_iSourceHeight == 0) {
        m_iSourceHeight = m_pImage->m_iHeight;
    }
    int top = offsets.top;
    int bottom = offsets.bottom;
    bool leftMirrored = offsets.left == -1;
    int left = leftMirrored ? offsets.right : offsets.left;
    bool rightMirrored = offsets.right == -1;
    int right = rightMirrored ? left : offsets.right;
    int unit = 0;
    renderer->SetTexture(unit, m_pImage);
    float topF = (float)top;
    int width = m_Layout.right - m_Layout.left;
    float bottomF = (float)bottom;
    int height = m_Layout.bottom - m_Layout.top;

    // the corners
    if (!leftMirrored) {
        renderer->DrawTexi(x, y, ToInt(ceilf((float)left * m_fScaleX)), ToInt(ceilf(topF * m_fScaleY)),
                           (int)m_iSourcePosX, (int)m_iSourcePosY, left, top, 0, 0);
        renderer->DrawTexi(x, ToInt((float)(height + y) - ceilf(bottomF * m_fScaleY)),
                           ToInt(ceilf((float)left * m_fScaleX)), ToInt(ceilf(bottomF * m_fScaleY)),
                           (int)m_iSourcePosX, ((int)m_iSourcePosY + (int)m_iSourceHeight) - bottom, left, bottom, 0, 0);
    }
    float rightF = (float)right;
    float rightWidth = ceilf(rightF * m_fScaleX);
    float cornerX, cornerY, cornerWidth, cornerHeight;
    int cornerU, cornerV;
    if (!rightMirrored) {
        renderer->DrawTexi(ToInt((float)(width + x) - rightWidth), y, ToInt(rightWidth),
                           ToInt(ceilf(topF * m_fScaleY)),
                           ((int)m_iSourcePosX + (int)m_iSourceWidth) - right, (int)m_iSourcePosY, right, top, 0, 0);
        cornerWidth = ceilf(rightF * m_fScaleX);
        cornerX = (float)(width + x) - cornerWidth;
        cornerHeight = ceilf(bottomF * m_fScaleY);
        cornerY = (float)(height + y) - cornerHeight;
        cornerU = ((int)m_iSourcePosX + (int)m_iSourceWidth) - right;
        cornerV = (int)m_iSourcePosY + (int)m_iSourceHeight;
    } else {
        renderer->DrawTexi(ToInt((float)(width + x) - rightWidth), y, ToInt(rightWidth),
                           ToInt(ceilf(topF * m_fScaleY)), (int)m_iSourcePosX, (int)m_iSourcePosY, left, top, 1, 0);
        cornerWidth = ceilf(rightF * m_fScaleX);
        cornerX = (float)(width + x) - cornerWidth;
        cornerHeight = ceilf(bottomF * m_fScaleY);
        cornerY = (float)(height + y) - cornerHeight;
        cornerU = (int)m_iSourcePosX;
        cornerV = (int)m_iSourcePosY + (int)m_iSourceHeight;
    }
    renderer->DrawTexi(ToInt(cornerX), ToInt(cornerY), ToInt(cornerWidth), ToInt(cornerHeight), cornerU, cornerV - bottom,
                       right, bottom, rightMirrored ? 1 : 0, 0);

    // the top and bottom edges
    if ((bool)m_bBorderTopBottomRepeated) {
        int tile = ((int)m_iSourceWidth - right) - left;
        int span = (width - left) - right;
        int tiles = 0;
        if (tile != 0) {
            tiles = span / tile;
        }
        int remaining = span;
        int offset = 0;
        for (int i = 0; i < tiles + 1; i++) {
            int part = tile;
            if (span < offset + tile) {
                part = remaining;
            }
            int flip = (tiles + 1) / 2 <= i ? 1 : 0;
            renderer->DrawTexi(left + x + offset, y, part, top, (int)m_iSourcePosX + left, (int)m_iSourcePosY, part, top,
                               flip, 0);
            renderer->DrawTexi(left + x + offset, (height + y) - bottom, part, bottom, (int)m_iSourcePosX + left,
                               ((int)m_iSourcePosY + (int)m_iSourceHeight) - bottom, part, bottom, flip, 0);
            remaining = remaining - tile;
            offset = offset + tile;
        }
    } else if (!leftMirrored) {
        int x0 = x;
        int y0 = y;
        float leftF = (float)left;
        float scaleX = m_fScaleX;
        float scaleY = m_fScaleY;
        float edgeX, edgeY, edgeWidth, edgeHeight;
        int edgeU, edgeV, edgeTexWidth, flip;
        if (rightMirrored) {
            int half = width / 2;
            int texWidth = 1;
            if (!m_bScaleFromOnePixel) {
                texWidth = (int)m_iSourceWidth / 2 - left;
            }
            renderer->DrawTexi(ToInt((float)x0 + ceilf(leftF * scaleX)), y0,
                               ToInt((float)half - ceilf(leftF * scaleX)), ToInt(ceilf(topF * scaleY)),
                               (int)m_iSourcePosX + left, (int)m_iSourcePosY, texWidth, top, 0, 0);
            int x1 = x;
            float scaleX1 = m_fScaleX;
            int y1 = y;
            float rest = (float)(width - width / 2);
            float scaleY1 = m_fScaleY;
            texWidth = 1;
            if (!m_bScaleFromOnePixel) {
                texWidth = (int)m_iSourceWidth / 2 - right;
            }
            renderer->DrawTexi(half + x1, y1, ToInt(rest - ceilf(rightF * scaleX1)), ToInt(ceilf(topF * scaleY1)),
                               (int)m_iSourcePosX + left, (int)m_iSourcePosY, texWidth, top, 1, 0);
            int x2 = x;
            float scaleX2 = m_fScaleX;
            int y2 = y;
            float scaleY2 = m_fScaleY;
            texWidth = 1;
            if (!m_bScaleFromOnePixel) {
                texWidth = (int)m_iSourceWidth / 2 - left;
            }
            renderer->DrawTexi(ToInt((float)x2 + ceilf(leftF * scaleX2)),
                               ToInt((float)(height + y2) - ceilf(bottomF * scaleY2)),
                               ToInt((float)half - ceilf(leftF * scaleX2)), ToInt(ceilf(bottomF * scaleY2)),
                               (int)m_iSourcePosX + left, ((int)m_iSourcePosY + (int)m_iSourceHeight) - bottom, texWidth,
                               bottom, 0, 0);
            edgeX = (float)(half + x);
            edgeHeight = ceilf(bottomF * m_fScaleY);
            edgeY = (float)(height + y) - edgeHeight;
            edgeWidth = rest - ceilf(rightF * m_fScaleX);
            edgeU = (int)m_iSourcePosX;
            edgeV = ((int)m_iSourcePosY + (int)m_iSourceHeight) - bottom;
            edgeTexWidth = 1;
            if (!m_bScaleFromOnePixel) {
                edgeTexWidth = (int)m_iSourceWidth / 2 - right;
            }
            flip = 1;
            renderer->DrawTexi(half + x, ToInt(edgeY), ToInt(edgeWidth), ToInt(edgeHeight), edgeU + left, edgeV,
                               edgeTexWidth, bottom, flip, 0);
        } else {
            int texWidth = 1;
            if (!m_bScaleFromOnePixel) {
                texWidth = ((int)m_iSourceWidth - right) - left;
            }
            renderer->DrawTexi(ToInt((float)x0 + ceilf(leftF * scaleX)), y0,
                               ToInt(((float)width - ceilf(leftF * scaleX)) - ceilf(rightF * scaleX)),
                               ToInt(ceilf(topF * scaleY)), (int)m_iSourcePosX + left, (int)m_iSourcePosY, texWidth, top, 0, 0);
            float leftWidth = leftF * m_fScaleX;
            int edgeXi = ToInt((float)x + leftWidth);
            edgeWidth = ((float)width - ceilf(leftWidth)) - ceilf(rightF * m_fScaleX);
            edgeHeight = ceilf(bottomF * m_fScaleY);
            edgeY = (float)(height + y) - edgeHeight;
            edgeU = (int)m_iSourcePosX;
            edgeV = ((int)m_iSourcePosY + (int)m_iSourceHeight) - bottom;
            edgeTexWidth = 1;
            if (!m_bScaleFromOnePixel) {
                edgeTexWidth = ((int)m_iSourceWidth - right) - left;
            }
            flip = 0;
            renderer->DrawTexi(edgeXi, ToInt(edgeY), ToInt(edgeWidth), ToInt(edgeHeight), edgeU + left, edgeV,
                               edgeTexWidth, bottom, flip, 0);
        }
        (void)edgeX;
    }

    // the left and right edges
    if ((bool)m_bBorderLeftRightRepeated) {
        int tile = ((int)m_iSourceHeight - top) - bottom;
        int offset = 0;
        int span = (height - top) - bottom;
        int tiles = 0;
        int remaining = span;
        if (tile != 0) {
            tiles = span / tile;
        }
        for (int i = 0; i <= tiles; i++) {
            int part = tile;
            if (span < offset + tile) {
                part = remaining;
            }
            renderer->DrawTexi(x, top + y + offset, left, part, (int)m_iSourcePosX, (int)m_iSourcePosY + top, left, part,
                               0, 0);
            renderer->DrawTexi((width + x) - right, top + y + offset, right, part,
                               ((int)m_iSourcePosX + (int)m_iSourceWidth) - right, (int)m_iSourcePosY + top, right,
                               part, 0, 0);
            remaining = remaining - tile;
            offset = offset + tile;
        }
    } else if (!leftMirrored) {
        int x0 = x;
        float heightF = (float)height;
        float scaleX = m_fScaleX;
        float topHeight = ceilf(topF * m_fScaleY);
        int edgeY0 = ToInt((float)y + topHeight);
        int edgeHeight0 = ToInt((heightF - ceilf(bottomF * m_fScaleY)) - topHeight);
        int texHeight = 1;
        if (!m_bScaleFromOnePixel) {
            texHeight = ((int)m_iSourceHeight - bottom) - top;
        }
        renderer->DrawTexi(x0, edgeY0, ToInt(ceilf((float)left * scaleX)), edgeHeight0, (int)m_iSourcePosX,
                           (int)m_iSourcePosY + top, left, texHeight, 0, 0);
        float edgeWidth = ceilf(rightF * m_fScaleX);
        float edgeX = (float)(width + x) - edgeWidth;
        float edgeTop = ceilf(topF * m_fScaleY);
        float edgeY = (float)y + edgeTop;
        float edgeHeight = (heightF - ceilf(bottomF * m_fScaleY)) - edgeTop;
        int edgeU, edgeV, flip;
        if (rightMirrored) {
            edgeU = (int)m_iSourcePosX;
            edgeV = (int)m_iSourcePosY;
            flip = 1;
        } else {
            edgeU = ((int)m_iSourcePosX + (int)m_iSourceWidth) - right;
            edgeV = (int)m_iSourcePosY;
            flip = 0;
        }
        texHeight = 1;
        if (!m_bScaleFromOnePixel) {
            texHeight = ((int)m_iSourceHeight - bottom) - top;
        }
        renderer->DrawTexi(ToInt(edgeX), ToInt(edgeY), ToInt(edgeWidth), ToInt(edgeHeight), edgeU, edgeV + top, right,
                           texHeight, flip, 0);
    }

    // the middle
    if ((bool)m_bBackgroundRepeated) {
        int tileWidth = ((int)m_iSourceWidth - left) - right;
        int spanWidth = (width - left) - right;
        int columns = 0;
        if (tileWidth != 0) {
            columns = spanWidth / tileWidth;
        }
        int tileHeight = ((int)m_iSourceHeight - top) - bottom;
        int offsetX = 0;
        int spanHeight = (height - top) - bottom;
        int rows = 0;
        int remainingWidth = spanWidth;
        if (tileHeight != 0) {
            rows = spanHeight / tileHeight;
        }
        for (int i = 0; i <= columns; i++) {
            int partWidth = remainingWidth;
            if (offsetX + tileWidth <= spanWidth) {
                partWidth = tileWidth;
            }
            int remainingHeight = spanHeight;
            int offsetY = 0;
            for (int j = 0; j <= rows; j++) {
                int partHeight = tileHeight;
                if (spanHeight < offsetY + tileHeight) {
                    partHeight = remainingHeight;
                }
                renderer->DrawTexi(left + x + offsetX, top + y + offsetY, partWidth, partHeight,
                                   (int)m_iSourcePosX + left, (int)m_iSourcePosY + top, partWidth, partHeight, 0, 0);
                remainingHeight = remainingHeight - tileHeight;
                offsetY = offsetY + tileHeight;
            }
            remainingWidth = remainingWidth - tileWidth;
            offsetX = offsetX + tileWidth;
        }
    } else if (!leftMirrored) {
        int x0 = x;
        int y0 = y;
        float leftWidth = (float)left * m_fScaleX;
        float scaleY = m_fScaleY;
        int middleX, middleWidth, middleHeight, texWidth, texHeight, flip;
        float middleY;
        if (rightMirrored) {
            texWidth = 1;
            if (!m_bScaleFromOnePixel) {
                texWidth = (int)m_iSourceWidth / 2 - left;
            }
            texHeight = 1;
            if (!m_bScaleFromOnePixel) {
                texHeight = ((int)m_iSourceHeight - top) - bottom;
            }
            renderer->DrawTexi(ToInt((float)x0 + leftWidth), ToInt((float)y0 + topF * scaleY), width / 2 - ToInt(leftWidth),
                               (height - ToInt(topF * scaleY)) - ToInt(bottomF * scaleY), (int)m_iSourcePosX + left,
                               (int)m_iSourcePosY + top, texWidth, texHeight, 0, 0);
            float topHeight = topF * m_fScaleY;
            middleX = width / 2 + x;
            middleY = (float)y + topHeight;
            middleWidth = (width - width / 2) - ToInt(rightF * m_fScaleX);
            middleHeight = (height - ToInt(topHeight)) - ToInt(bottomF * m_fScaleY);
            texWidth = 1;
            if (!m_bScaleFromOnePixel) {
                texWidth = (int)m_iSourceWidth / 2 - right;
            }
            texHeight = 1;
            if (!m_bScaleFromOnePixel) {
                texHeight = ((int)m_iSourceHeight - top) - bottom;
            }
            flip = 1;
        } else {
            middleX = ToInt((float)x0 + leftWidth);
            middleY = (float)y0 + topF * scaleY;
            middleWidth = (width - ToInt(leftWidth)) - ToInt(rightF * m_fScaleX);
            middleHeight = (height - ToInt(topF * scaleY)) - ToInt(bottomF * scaleY);
            texWidth = 1;
            if (!m_bScaleFromOnePixel) {
                texWidth = ((int)m_iSourceWidth - left) - right;
            }
            texHeight = 1;
            if (!m_bScaleFromOnePixel) {
                texHeight = ((int)m_iSourceHeight - top) - bottom;
            }
            flip = 0;
        }
        renderer->DrawTexi(middleX, ToInt(middleY), middleWidth, middleHeight, (int)m_iSourcePosX + left,
                           (int)m_iSourcePosY + top, texWidth, texHeight, flip, 0);
    }
}

// 0x399c5c
NineGridLayer *NineGridLayer::CreateLayerFromImage(const char *name)
{
    NineGridLayer *layer = new NineGridLayer();
    layer->m_sImageName = name;
    return layer;
}

// 0x399cb0
NineGridLayer *NineGridLayer::CreateLayerFromImage(const String &name)
{
    return CreateLayerFromImage(name.c_str());
}

// 0x32f0d8: only sets the texture, and only when the layer has an image but no image name
void NineGridLayer::__Paint(Renderer *renderer, const int &, const int &)
{
    if (m_pImage != nullptr) {
        bool empty = m_sImageName.m_sValue.IsEmpty();
        if (empty) {
            int unit = 0;
            renderer->SetTexture(unit, m_pImage);
        }
    }
}

// 0x2de0fc
bool NineGridLayer::IsValid()
{
    return m_pImage != nullptr;
}

// 0x2de10c
ImageData *NineGridLayer::GetImage()
{
    return m_pImage;
}

// 0x2de114
void NineGridLayer::SetImage(ImageData *image)
{
    m_pImage = image;
}

// 0x32b964
void NineGridLayer::SetImageName(const char *name)
{
    m_sImageName = name;
}

// 0x2de11c
void NineGridLayer::SetScaleFromOnePixel(bool one)
{
    m_bScaleFromOnePixel = one;
}

// 0x2f2160: the offsets (left, top, right, bottom) for the image, from the reference size when there is one (-1 is
// kept), times the scale when asked
nwRectT<int> NineGridLayer::GetOffsets(bool scaled)
{
    nwRectT<int> offsets;
    offsets.bottom = 0;
    offsets.right = 0;
    offsets.top = 0;
    offsets.left = 0;
    int left = (int)m_iLeftOffset;
    int right = (int)m_iRightOffset;
    int top = (int)m_iTopOffset;
    int bottom = (int)m_iBottomOffset;
    if ((int)m_iRefferenceTextureWidth != 0) {
        if (left != -1) {
            int product = left * (int)m_pImage->m_iWidth;
            int reference = (int)m_iRefferenceTextureWidth;
            left = 0;
            if (reference != 0) {
                left = product / reference;
            }
            if (scaled) {
                left = ToInt((float)left * m_fScaleX);
            }
        }
        if (right != -1) {
            int product = right * (int)m_pImage->m_iWidth;
            int reference = (int)m_iRefferenceTextureWidth;
            right = 0;
            if (reference != 0) {
                right = product / reference;
            }
            if (scaled) {
                right = ToInt((float)right * m_fScaleX);
            }
        }
    }
    if ((int)m_iRefferenceTextureHeight != 0) {
        if (top != -1) {
            int product = top * (int)m_pImage->m_iHeight;
            int reference = (int)m_iRefferenceTextureHeight;
            top = 0;
            if (reference != 0) {
                top = product / reference;
            }
            if (scaled) {
                top = ToInt((float)top * m_fScaleY);
            }
        }
        if (bottom != -1) {
            int product = bottom * (int)m_pImage->m_iHeight;
            int reference = (int)m_iRefferenceTextureHeight;
            bottom = 0;
            if (reference != 0) {
                bottom = product / reference;
            }
            if (scaled) {
                bottom = ToInt((float)bottom * m_fScaleY);
            }
        }
    }
    offsets.left = left;
    offsets.right = right;
    offsets.top = top;
    offsets.bottom = bottom;
    return offsets;
}

// 0x2f5470: with a reference size the coordinates are scaled to the image
void NineGridLayer::SetTextureCoordinates(int x, int y, int width, int height)
{
    m_iSourcePosX = x;
    m_iSourcePosY = y;
    m_iSourceWidth = width;
    m_iSourceHeight = height;
    if ((int)m_iRefferenceTextureWidth != 0) {
        int product = (int)m_iSourcePosX * (int)m_pImage->m_iWidth;
        int reference = (int)m_iRefferenceTextureWidth;
        int value = 0;
        if (reference != 0) {
            value = product / reference;
        }
        m_iSourcePosX = value;
        product = (int)m_iSourceWidth * (int)m_pImage->m_iWidth;
        reference = (int)m_iRefferenceTextureWidth;
        value = 0;
        if (reference != 0) {
            value = product / reference;
        }
        m_iSourceWidth = value;
    }
    if ((int)m_iRefferenceTextureHeight != 0) {
        int product = (int)m_iSourcePosY * (int)m_pImage->m_iHeight;
        int reference = (int)m_iRefferenceTextureHeight;
        int value = 0;
        if (reference != 0) {
            value = product / reference;
        }
        m_iSourcePosY = value;
        product = (int)m_iSourceHeight * (int)m_pImage->m_iHeight;
        reference = (int)m_iRefferenceTextureHeight;
        value = 0;
        if (reference != 0) {
            value = product / reference;
        }
        m_iSourceHeight = value;
    }
}

// 0x2f55e8
void NineGridLayer::SetOffsets(int left, int right, int top, int bottom)
{
    m_iLeftOffset = left;
    m_iRightOffset = right;
    m_iTopOffset = top;
    m_iBottomOffset = bottom;
}

// 0x2f5664
void NineGridLayer::SetRefferenceTextureSize(int width, int height)
{
    m_iRefferenceTextureWidth = width;
    m_iRefferenceTextureHeight = height;
}

// 0x2f6590
void NineGridLayer::SetBorderLeftRightRepeated(bool repeated)
{
    m_bBorderLeftRightRepeated = repeated;
}

// 0x2f6598
void NineGridLayer::SetBorderTopBottomRepeated(bool repeated)
{
    m_bBorderTopBottomRepeated = repeated;
}

// 0x2f65a0
void NineGridLayer::SetBackgroundRepeated(bool repeated)
{
    m_bBackgroundRepeated = repeated;
}

} } }
