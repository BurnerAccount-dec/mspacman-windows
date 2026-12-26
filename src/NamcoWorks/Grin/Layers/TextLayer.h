// NamcoWorks::Grin::Layers::TextLayer (libfmk.so, arm64): a layer that writes its text (or, as the default caption,
// its widget's caption) in its own font or its widget's, and can fit its size to the text.
#pragma once
#include "NamcoWorks/Grin/Layers/Layer.h"

namespace NamcoWorks { namespace System {
namespace Importers { class Font; }
namespace Text { class TextRenderer; }
} }

namespace NamcoWorks { namespace Grin { namespace Layers {

class TextLayer : public Layer
{
public:
    System::Importers::Font *m_pFont;                           // 0x1b8: none takes the widget's
    bool m_bToDoUpdateSize;                                     // 0x1c0: fit the size at the next paint
    System::Reflection::nw_property_resource m_sFontName;      // 0x1c8: "Font name"
    System::Reflection::nw_property_int m_iFontLetterSpacing;  // 0x210
    System::Reflection::nw_property_int m_iFontSpaceSpacing;   // 0x228: "Space width"
    System::Reflection::nw_property_int m_iFontSize;           // 0x240: "Font height", -1
    System::Reflection::nw_property_stringUTF8 m_sCaption;     // 0x258: "Text"
    System::Reflection::nw_property_bool m_bIsDefaultTextLayer;    // 0x288: "Default caption": writes the widget's
    System::Reflection::nw_property_enum m_eFitMode;           // 0x2b0: None (0), Auto-fit on X (1), Auto-fit on Y (2),
                                                                //        Crop layout to text (3)
    System::Reflection::nw_property_enum m_eTextHAlign;        // 0x2d8: Left (0), Right (1), Center (2)
    System::Reflection::nw_property_enum m_eTextVAlign;        // 0x300: Top (0), Bottom (1), Center (2)

    static System::Reflection::ClassDesc *CD;

    explicit TextLayer(System::Text::TextRenderer *renderer);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~TextLayer() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    void DoAddProperties() override;
    void UpdateSize() override;
    void UpdateSpecific(long long ticks) override;
    void PaintSpecific(System::Rendering::Renderer *renderer, const int &x, const int &y, const int &width,
                       const int &height) override;

    System::Importers::Font *GetFont();
    int GetFontSize();
    void UpdateFont(System::Reflection::nw_property *property);
};

} } }
