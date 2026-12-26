// NamcoWorks::Grin::Effects::GradientFill (libfmk.so, arm64): a widget's "Gradient" fill mode, four corner colours
// that the renderer's raster drawing is shaded with while the widget paints. It is only applied when a corner is not
// white.
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"

namespace NamcoWorks { namespace System { namespace Rendering { class Renderer; } } }

namespace NamcoWorks { namespace Grin {

class Widget;

namespace Effects {

class GradientFill : public System::Reflection::nwObject
{
public:
    bool m_bActive;                                         // 0x0a: a corner is not white
    System::Reflection::nw_property_color m_cTopLeftColor;      // 0x10
    System::Reflection::nw_property_color m_cTopRightColor;     // 0x28
    System::Reflection::nw_property_color m_cBottomRightColor;  // 0x40
    System::Reflection::nw_property_color m_cBottomLeftColor;   // 0x58

    static System::Reflection::ClassDesc *CD;

    GradientFill();
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~GradientFill() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    void DoAddProperties() override;

    void Begin(System::Rendering::Renderer *renderer, Widget *widget);
    void End(System::Rendering::Renderer *renderer);
};

} } }
