// NamcoWorks::Grin::Layers::ColorLayer (libfmk.so, arm64): a layer that fills its rectangle with the renderer's
// colour (the layer's own colour multiplies it while it paints).
#pragma once
#include "NamcoWorks/Grin/Layers/Layer.h"

namespace NamcoWorks { namespace Grin { namespace Layers {

class ColorLayer : public Layer
{
public:
    static System::Reflection::ClassDesc *CD;

    ColorLayer();
    explicit ColorLayer(NamcoWorksApi::Types::Color color);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~ColorLayer() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void UpdateSize() override;
    void UpdateSpecific(long long ticks) override;
    void PaintSpecific(System::Rendering::Renderer *renderer, const int &x, const int &y, const int &width,
                       const int &height) override;
};

} } }
