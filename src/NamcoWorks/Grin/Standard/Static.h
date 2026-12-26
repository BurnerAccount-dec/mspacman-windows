// NamcoWorks::Grin::Standard::Static (libfmk.so, arm64): a label: a layered widget whose text layer, when it is the
// widget's caption, is drawn in the text colour over the whole widget.
#pragma once
#include "NamcoWorks/Grin/LayeredWidget.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

class Static : public LayeredWidget
{
public:
    System::Reflection::nw_property_bool m_bAutoSize;       // 0x5c8: "Autosize"; not read by the library
    System::Reflection::nw_property_object m_p5f0;          // 0x5f0: never set or added
    System::Reflection::nw_property_float m_nAngle;         // 0x620: "Angle"; not read by the library

    static System::Reflection::ClassDesc *CD;

    Static(const char *name);
    Static(bool layers);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Static() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void DoAddProperties() override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;

    void Init(bool layers);
};

} } }
