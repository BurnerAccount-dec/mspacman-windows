// GradientLayer (libfmk.so, arm64): a layer filled with a colour for each corner and the colours between them. The
// layer's own colour multiplies them.
#pragma once
#include "NamcoWorks/Grin/Layers/Layer.h"

class GradientLayer : public NamcoWorks::Grin::Layers::Layer
{
public:
    NamcoWorksApi::Types::Color m_TopLeft;      // 0x1b8
    NamcoWorksApi::Types::Color m_TopRight;     // 0x1bc
    NamcoWorksApi::Types::Color m_BottomLeft;   // 0x1c0
    NamcoWorksApi::Types::Color m_BottomRight;  // 0x1c4

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    GradientLayer();
    GradientLayer(NamcoWorksApi::Types::Color topLeft, NamcoWorksApi::Types::Color topRight,
                  NamcoWorksApi::Types::Color bottomLeft, NamcoWorksApi::Types::Color bottomRight);
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void UpdateSize() override;
    void UpdateSpecific(long long ticks) override;
    void PaintSpecific(NamcoWorks::System::Rendering::Renderer *renderer, const int &x, const int &y, const int &width,
                       const int &height) override;
};
