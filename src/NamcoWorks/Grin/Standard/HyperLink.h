// NamcoWorks::Grin::Standard::HyperLink (libfmk.so, arm64): a link drawn as text, underlined while it is pressed (or
// always); letting go of it broadcasts a selected event. The rich text widget makes one over each linked piece of text.
#pragma once
#include "NamcoWorks/Grin/Widget.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

class HyperLink : public Widget
{
public:
    bool m_bPressed;                                        // 0x540: down and not let go
    bool m_bSizePending;                                    // 0x541: the caption changed since the last paint
    System::Reflection::nw_property_bool m_bShowUnderline;  // 0x548: "Show underline"; Yes
    System::Reflection::nw_property_bool m_bAutoSize;       // 0x570: "Auto size"; Yes: sized to the caption when painted
    const char *m_szAddress;                                // 0x598: the link (set by the rich text widget)
    float m_fScaleX;                                        // 0x5a0: the text's scale (set by the rich text widget)
    float m_fScaleY;                                        // 0x5a4
    NamcoWorksApi::Types::Color m_Color;                    // 0x5a8: the text's and the underline's

    static System::Reflection::ClassDesc *CD;

    HyperLink(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~HyperLink() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void DoAddProperties() override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnCaptionChanged() override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
};

} } }
