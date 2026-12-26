// NamcoWorks::Grin::Layers::MomongaLayer (libfmk.so, arm64): a layer that draws a Momonga sprite's animation, frame
// or module (a module is stretched to the layer). The sprite is a loaded resource, or one made from a single image.
#pragma once
#include "NamcoWorks/Grin/Layers/Layer.h"

namespace NamcoWorks { namespace System { namespace Importers {
class ImageData;
namespace Momonga { class MomongaSprite; }
} } }

namespace NamcoWorks { namespace Grin { namespace Layers {

class MomongaLayer : public Layer
{
public:
    System::Importers::Momonga::MomongaSprite *m_pMomonga;  // 0x1b8
    bool m_bSharedMomonga;                                  // 0x1c0: a loaded resource, not deleted with the layer
    int m_iAnim;                                            // 0x1c4: -1 for none
    int m_iFrame;                                           // 0x1c8: of the animation when there is one
    int m_iModule;                                          // 0x1cc
    float m_fScaleX;                                        // 0x1d0: 1
    float m_fScaleY;                                        // 0x1d4: 1
    NamcoWorksApi::Types::nwRectT<int> m_ModulesBound;      // 0x1d8: set by HasModuleWithPrefix
    long long m_nAnimTimer;                                 // 0x1e8: milliseconds at the last frame change
    System::Reflection::nw_property_int m_iPaintFlags;      // 0x1f0: not a property; 0
    System::Reflection::nw_property_resource m_sMomongaName;    // 0x208: "Momonga"; setting it loads the sprite
    System::Reflection::nw_property_int m_nMomongaId;       // 0x250: -1
    System::Reflection::nw_property_resource m_sImageName;  // 0x268: "Image"; a sprite of the whole image
    System::Reflection::nw_property_string m_sPaintAnim;    // 0x2b0: "Animation", by name
    System::Reflection::nw_property_string m_sPaintFrame;   // 0x2f8: "Frame", by name
    System::Reflection::nw_property_string m_sPaintModule;  // 0x340: "Module (prefix)": by name, then by part of it
    System::Reflection::nw_property_enum m_bLooping;        // 0x388: "Loop", Yes (1) or No (0)
    System::Reflection::nw_property_float m_fAnimFramerate; // 0x3b0: frames a second, 25

    static System::Reflection::ClassDesc *CD;

    MomongaLayer();
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~MomongaLayer() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    void DoAddProperties() override;
    void UpdateSize() override;
    void UpdateSpecific(long long ticks) override;
    void PaintSpecific(System::Rendering::Renderer *renderer, const int &x, const int &y, const int &width,
                       const int &height) override;

    static MomongaLayer *CreateLayerFromImage(const char *name);
    static MomongaLayer *CreateLayerFromModule(const char *momonga, const char *module);
    void ResetAnimTimer();
    bool IsValid();
    void SetScale(float scaleX, float scaleY);
    System::Importers::Momonga::MomongaSprite *GetMomonga();
    System::Importers::ImageData *GetImage();
    void EnableMomongaFields(bool enable);
    void UpdateAnimFrame();
    int HasModuleWithPrefix(const char *prefix);
    void DeleteMomonga();
    void SetParameters(System::Importers::Momonga::MomongaSprite *momonga, const int &anim, const int &frame,
                       const int &module);
    void PaintModuleScaled(System::Rendering::Renderer *renderer, int module, const int &x, const int &y,
                           const int &width, const int &height, bool repeated);
    void __Paint(System::Rendering::Renderer *renderer, const int &x, const int &y);
};

} } }
