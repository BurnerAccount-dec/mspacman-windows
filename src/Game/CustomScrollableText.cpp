// CustomScrollableText, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CustomScrollableText.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Text/TextManager.h"

using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Text::TextManager;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;

ClassDesc *CustomScrollableText::CD;

// 0x3b39dc, with Init (0x3b3908): the text can be pulled 30 past its ends
CustomScrollableText::CustomScrollableText(int x, int y, int width, int height)
{
    SetLayout(x, y, width, height);
    m_pText = new RichTextWidget("RichTextWidget");
    m_pText->SetScrollElasticity(30, 30);
    m_pText->SetHAllign(TextRenderer::TRHALLIGN_LEFT);
    m_pText->SetLayout(0, 0, width, height);
    m_pText->SetBkgColor(Color::TRANSPARENCY);
    m_pText->SetParent(this);
}

// 0x2b399c
ClassDesc *CustomScrollableText::GetCD()
{
    return CD;
}

// 0x364704
bool CustomScrollableText::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3559a8
bool CustomScrollableText::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3ec7d0: a text in the font and colour of a settings text. One that does not fit is made again, narrower by the
// scroll bar.
void CustomScrollableText::SetCustomText(const StringUTF8 &text, const String &settingsKey)
{
    StringUTF8 markup(text);
    if (TextManager::m_pKernelModuleInst != nullptr)
        markup = *TextManager::m_pKernelModuleInst->GetString(settingsKey) + text;
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    m_pText->BuildRTObject(markup.c_str());
    if (height < GetTextHeight()) {
        m_pText->SetLayout(0, 0, width - CustomMenuTextAppearance::GetCustomScrollBarSize(), GetTextHeight());
        m_pText->BuildRTObject(markup.c_str());
    }
    if (height < GetTextHeight())
        height = GetTextHeight();
    m_pText->SetLayout(0, 0, m_pText->m_Layout.right - m_pText->m_Layout.left, height);
}

// 0x3b3a54
void CustomScrollableText::SetTextHAllign(TextRenderer::_ETRHALLIGN align)
{
    m_pText->SetHAllign(align);
}

// 0x3b3b08
void CustomScrollableText::SetTextVAllign(TextRenderer::_ETRVALLIGN align)
{
    m_pText->SetVAllign(align);
}

// 0x3183d4
int CustomScrollableText::GetTextHeight()
{
    return m_pText->m_Bounds.bottom - m_pText->m_Bounds.top;
}

// 0x2caa0c
void CustomScrollableText::TryToScroll(int speed)
{
    m_pText->ScrollInertial(0.0f, (float)speed);
}
