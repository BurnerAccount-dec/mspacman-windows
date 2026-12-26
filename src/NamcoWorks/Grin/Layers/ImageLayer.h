// NamcoWorks::Grin::Layers::ImageLayer (libfmk.so, arm64): a layer that draws a part of an image (by default the
// whole of it), scaled to fit, scaled keeping its aspect inside or cropped, or repeated.
#pragma once
#include "NamcoWorks/Grin/Layers/Layer.h"

namespace NamcoWorks { namespace System { namespace Importers { class ImageData; } } }

namespace NamcoWorks { namespace Grin { namespace Layers {

class ImageLayer : public Layer
{
public:
    System::Reflection::nw_property_enum m_ePaintMode;      // 0x1b8: Scaled to fit (0), Scaled keeping aspect inside (1),
                                                            //        Scaled keeping aspect crop (2), Repeated (3)
    System::Reflection::nw_property_string m_sImageName;    // 0x1e0: setting it loads the image
    System::Reflection::nw_property_int m_iSourcePosX;      // 0x228
    System::Reflection::nw_property_int m_iSourcePosY;      // 0x240
    System::Reflection::nw_property_int m_iSourceWidth;     // 0x258: 0 takes the image's width at the next paint
    System::Reflection::nw_property_int m_iSourceHeight;    // 0x270: 0 takes the image's height at the next paint
    System::Importers::ImageData *m_pImage;                 // 0x288

    static System::Reflection::ClassDesc *CD;

    ImageLayer();
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~ImageLayer() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    void DoAddProperties() override;
    void UpdateSize() override;
    void UpdateSpecific(long long ticks) override;
    void PaintSpecific(System::Rendering::Renderer *renderer, const int &x, const int &y, const int &width,
                       const int &height) override;

    static ImageLayer *CreateLayerFromImage(const char *name);
    static ImageLayer *CreateLayerFromImageData(System::Importers::ImageData *image);
    void __Paint(System::Rendering::Renderer *renderer, const int &x, const int &y);
    bool IsValid();
    System::Importers::ImageData *GetImage();
    void SetTextureCoordinates(int x, int y, int width, int height);
    void SetPaintMode(int mode);
    void SetImageName(const char *name);
    void FitToImage();
};

} } }
