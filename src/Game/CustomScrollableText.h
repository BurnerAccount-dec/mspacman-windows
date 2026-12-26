// CustomScrollableText (libfmk.so, arm64): a text that scrolls when it is higher than its place, with a scroll bar on
// its right.
#pragma once
#include "Game/CustomMenuScrollableContainer.h"
#include "NamcoWorks/System/Text/TextRenderer.h"

namespace NamcoWorks { namespace Grin { namespace Standard { class RichTextWidget; } } }

class CustomScrollableText : public CustomMenuScrollableContainer
{
public:
    NamcoWorks::Grin::Standard::RichTextWidget *m_pText;    // 0x548: as high as the text, or as its place

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    CustomScrollableText(int x, int y, int width, int height);
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;

    void SetCustomText(const NamcoWorksApi::Types::StringUTF8 &text, const NamcoWorksApi::Types::String &settingsKey);
    void SetTextHAllign(NamcoWorks::System::Text::TextRenderer::_ETRHALLIGN align);
    void SetTextVAllign(NamcoWorks::System::Text::TextRenderer::_ETRVALLIGN align);
    int GetTextHeight();
    void TryToScroll(int speed);
};
