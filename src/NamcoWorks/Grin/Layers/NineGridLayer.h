// NamcoWorks::Grin::Layers::NineGridLayer (libfmk.so, arm64): a frame drawn from nine parts of an image: four
// corners kept at their size (scaled by the layer's scale), the edges and the middle stretched or repeated to fill
// the layer. An offset of -1 mirrors the other side's.
#pragma once
#include "NamcoWorks/Grin/Layers/Layer.h"

namespace NamcoWorks { namespace System { namespace Importers { class ImageData; } } }

namespace NamcoWorks { namespace Grin { namespace Layers {

class NineGridLayer : public Layer
{
public:
    System::Reflection::nw_property_string m_sImageName;            // 0x1b8: "Image"; setting it loads the image
    System::Reflection::nw_property_int m_iSourcePosX;              // 0x200
    System::Reflection::nw_property_int m_iSourcePosY;              // 0x218
    System::Reflection::nw_property_int m_iSourceWidth;             // 0x230: 0 takes the image's width when painted
    System::Reflection::nw_property_int m_iSourceHeight;            // 0x248
    System::Reflection::nw_property_int m_iLeftOffset;              // 0x260: -1 mirrors the right side
    System::Reflection::nw_property_int m_iRightOffset;             // 0x278: -1 mirrors the left side
    System::Reflection::nw_property_int m_iTopOffset;               // 0x290
    System::Reflection::nw_property_int m_iBottomOffset;            // 0x2a8
    System::Reflection::nw_property_bool m_bBorderLeftRightRepeated;    // 0x2c0
    System::Reflection::nw_property_bool m_bBorderTopBottomRepeated;    // 0x2e8
    System::Reflection::nw_property_bool m_bBackgroundRepeated;         // 0x310
    System::Reflection::nw_property_int m_iRefferenceTextureWidth;  // 0x338: when not 0, offsets and texture
    System::Reflection::nw_property_int m_iRefferenceTextureHeight; // 0x350:   coordinates are for an image this size
    float m_fScaleX;                                                // 0x368: 1
    float m_fScaleY;                                                // 0x36c: 1
    bool m_bScaleFromOnePixel;                                      // 0x370: the stretched parts take one texel
    System::Importers::ImageData *m_pImage;                         // 0x378

    static System::Reflection::ClassDesc *CD;

    NineGridLayer();
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~NineGridLayer() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    void DoAddProperties() override;
    void UpdateSize() override;
    void UpdateSpecific(long long ticks) override;
    void PaintSpecific(System::Rendering::Renderer *renderer, const int &x, const int &y, const int &width,
                       const int &height) override;

    static NineGridLayer *CreateLayerFromImage(const char *name);
    static NineGridLayer *CreateLayerFromImage(const NamcoWorksApi::Types::String &name);
    void __Paint(System::Rendering::Renderer *renderer, const int &x, const int &y);
    bool IsValid();
    System::Importers::ImageData *GetImage();
    void SetImage(System::Importers::ImageData *image);
    void SetImageName(const char *name);
    void SetScaleFromOnePixel(bool one);
    NamcoWorksApi::Types::nwRectT<int> GetOffsets(bool scaled);
    void SetTextureCoordinates(int x, int y, int width, int height);
    void SetOffsets(int left, int right, int top, int bottom);
    void SetRefferenceTextureSize(int width, int height);
    void SetBorderLeftRightRepeated(bool repeated);
    void SetBorderTopBottomRepeated(bool repeated);
    void SetBackgroundRepeated(bool repeated);
};

} } }
