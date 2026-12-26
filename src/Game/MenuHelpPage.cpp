// MenuHelpPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuHelpPage.h"
#include "Game/CustomScrollableText.h"
#include "Game/GradientLayer.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Text/TextManager.h"

using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Text::TextManager;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;

ClassDesc *MenuHelpPage::CD;

// 0x3d3c28
MenuHelpPage::MenuHelpPage() : m_nScrollSpeed(0)
{
}

// 0x3d654c
MenuHelpPage::~MenuHelpPage()
{
}

// 0x3d3c74
void *MenuHelpPage::InstantiateClass()
{
    return new MenuHelpPage();
}

// 0x2b3b20
ClassDesc *MenuHelpPage::GetCD()
{
    return CD;
}

// 0x3642d8
bool MenuHelpPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354a2c
bool MenuHelpPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fb05c: the text is selected first
void MenuHelpPage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
    m_bTextSelected = true;
    m_bTextHeld = false;
    HighlightFocusedArea();
}

// 0x3faeac: the button is the second one, as if the text was the first
void MenuHelpPage::CreateMenu()
{
    ReplaceHelpSpecialWords();
    SetBackgroundType(BACKGROUND_TEXT, "HELP");
    SetCustomMenuText("HELP_TEXT");
    m_nCurrentButton = 1;
    m_nButtons = m_nButtons + 1;
    m_nScrollSpeed = (int)((float)(m_Layout.bottom - m_Layout.top) / 480.0f * 8.0f);
    AddSimpleMenuButton("clyde", "BACK", ACTION_BACK, 1, 1);
}

// 0x3ecfb4: what stands in the help text for its longer parts. (With a game controller made for phones, the game also
// puts a picture of its buttons there.)
void MenuHelpPage::ReplaceHelpSpecialWords()
{
    TextManager *texts = TextManager::m_pKernelModuleInst;
    if (texts == nullptr)
        return;
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    const char *scale = (width < height ? width : height) < 1000 ? "1" : "2";
    StringUTF8 value = String("<image name=\"") +
                   PacManTEWindow::GetInstance()->GetPooledResourceName(ResourcesPool::IMAGE_TRUSTE) +
                   String("\" scalex=\"") + String(scale) + String("\" scaley=\"") + String(scale) + String("\" />");
    String word("$TRUSTE_IMAGE$");
    texts->replaceSpecialWord(word, value);
    static const char *const words[][2] = {
        { "$MOGA_CONTROLS_IMAGE$", nullptr },
        { "$MOGA_CONTROLS$", nullptr },
        { "$HELP_ABOUT_NAMCO_SUPPORT$", "HELP_TEXT_NAMCO_SUPPORT" },
        { "$HELP_ABOUT_FMOD$", "HELP_TEXT_FMOD" },
        { "$HELP_ABOUT_EULA$", "HELP_TEXT_EULA" },
        { "$HELP_ABOUT_APACHE$", "HELP_TEXT_APACHE" },
        { "$HELP_ABOUT_TRUSTE$", "HELP_ABOUT_NO_TEXT" },
    };
    for (const auto &pair : words) {
        word = pair[0];
        value = pair[1] != nullptr ? *texts->GetString(String(pair[1])) : StringUTF8();
        texts->replaceSpecialWord(word, value);
    }
}

// 0x3e18b0
void MenuHelpPage::ProcessInputEvent(int input)
{
    ProcessInputEventInScrollingPage(input, m_nScrollSpeed);
    HighlightFocusedArea();
}

// 0x2caa38
void MenuHelpPage::ScrollUsingInput(int amount)
{
    m_pScrollableText->TryToScroll(amount);
}

// 0x38f994: the blue behind the text: dark when the button is selected, half clear when the text is, and bright while
// it is held
void MenuHelpPage::HighlightFocusedArea()
{
    if (m_pTextGradient == nullptr)
        return;
    unsigned int colour = m_bTextHeld ? 0xffff80ff : m_bTextSelected ? 0x80ff80ff : 0xcc6a0028;
    m_pTextGradient->SetColor(Color((int)colour));
}

// 0x3d1f7c
void MenuHelpPage::DoAction(unsigned int action)
{
    if (action == ACTION_BACK)
        PacManTEWindow::GetInstance()->GetGameInstance()->DoBackFromPage(this, false);
}
