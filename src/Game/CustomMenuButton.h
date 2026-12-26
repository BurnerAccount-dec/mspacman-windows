// CustomMenuButton (libfmk.so, arm64): a menu button: a frame, an icon and a text, on a standard Button that takes the
// touches. Pressed, it runs its page's DoAction with its number. CustomMenuButtonInterface is what a page knows of a
// button. A button with options shows the
// current one at its right end and moves on to the next each time it is pressed; one with a number has an arrow at each
// side of it. The buttons with only an icon, and the rows of buttons, come with the pages that use them.
#pragma once
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/System/Text/TextRenderer.h"
#include <vector>

namespace NamcoWorks {
namespace Grin { namespace Standard { class Button; class RichTextWidget; } }
namespace System { namespace Importers { namespace Momonga { class MomongaSprite; } } }
}

class CustomMenuButtonInterface : public NamcoWorks::Grin::LayeredWidget
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    CustomMenuButtonInterface();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    virtual void RefreshButton() = 0;                   // 0x250: makes its parts again, for its size
    virtual void SetButtonFocused(bool focused) = 0;    // 0x280
    virtual void SetButtonSelected() = 0;               // 0x288: as if it was pressed and let go
};

class CustomMenuButton : public CustomMenuButtonInterface
{
public:
    struct Option
    {
        const char *text;       // its key
        unsigned int action;    // for the page's DoAction when it becomes the current one
    };

    NamcoWorks::System::Importers::Momonga::MomongaSprite *m_pFrameSprite;  // 0x5f8
    NamcoWorks::System::Importers::Momonga::MomongaSprite *m_pIconSprite;   // 0x600: null for none; the text is in the middle
    NamcoWorksApi::Types::String m_sIcon;                                   // 0x610: a module of the icon sprite
    NamcoWorks::Grin::LayeredWidget *m_pToggle;                             // 0x650: the sign of a button with options
    NamcoWorks::Grin::Standard::Button *m_pRightArrow;                      // 0x650 too: of a button with a number
    NamcoWorks::Grin::Standard::Button *m_pLeftArrow;                       // 0x658
    NamcoWorks::Grin::Standard::Button *m_pButton;                          // 0x660
    std::vector<Option> m_Options;                                          // 0x668 and 0x698
    int m_nCurrentOption;                                                   // 0x6c8: or the number
    NamcoWorksApi::Types::String m_sText;                                   // 0x6e0: a text's key
    NamcoWorks::Grin::Standard::RichTextWidget *m_pText;                    // 0x710
    NamcoWorks::Grin::Standard::RichTextWidget *m_pOptionText;              // 0x718: or the number
    unsigned int m_uAction;                                                 // 0x720: for the page's DoAction
    bool m_bTwoRows;                                                        // 0x72d: the option is below the text
    int m_nTextTop, m_nTextHeight;                                          // 0x734, 0x730: with two rows
    int m_nOptionTop, m_nOptionHeight;                                      // 0x73c, 0x738
    int m_nMaximum;                                                         // 0x740: of the number, from 1; 0 for none
    int m_nNumberWidth;                                                     // 0x748: the place it has

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    CustomMenuButton(const NamcoWorksApi::Types::String &icon, const NamcoWorksApi::Types::String &text,
                     unsigned int action, int width, int height,
                     NamcoWorks::System::Importers::Momonga::MomongaSprite *frameSprite,
                     NamcoWorks::System::Importers::Momonga::MomongaSprite *iconSprite,
                     const std::vector<Option> &options = {}, int maximum = 0);
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void RefreshButton() override;
    void SetButtonFocused(bool focused) override;
    void SetButtonSelected() override;

    NamcoWorks::Grin::Standard::Button *GetMainButton();
    bool IsOptionsButton();
    bool IsNumericButton();
    void ChangeNumber(int by);
    void SetCustomMenuButtonCurrentOption(int option);
    bool GetMainTextIsMultiRow();
    void DoActionId(int action);

private:
    static void OnPressed(void *self, void *button);
    static void OnReleased(void *self, void *button);
    static void OnLeftArrowReleased(void *self, void *button);
    NamcoWorks::Grin::Standard::Button *MakeArrow(void (*onReleased)(void *, void *));
    NamcoWorksApi::Types::nwRectT<int> GetPositionFromModule(const char *module);
    NamcoWorksApi::Types::nwRectT<int> GetIconPosition();
    NamcoWorksApi::Types::nwRectT<int> GetMainTextPosition();
    void UpdateFrameLayer(unsigned int state, const char *look);
    void UpdateFrame();
    NamcoWorksApi::Types::nwRectT<int> GetOptionsTextPosition();
    NamcoWorksApi::Types::nwRectT<int> GetRightArrowPosition();
    NamcoWorksApi::Types::nwRectT<int> GetNumericTextPosition();
    NamcoWorksApi::Types::nwRectT<int> GetLeftArrowPosition();
    static NamcoWorks::Grin::Standard::RichTextWidget *MakeTextWidget(
        NamcoWorks::System::Text::TextRenderer::_ETRHALLIGN align);
    static void SetText(NamcoWorks::Grin::Standard::RichTextWidget *widget, const NamcoWorksApi::Types::String &key);
    static void Place(NamcoWorks::Grin::Widget *widget, const NamcoWorksApi::Types::nwRectT<int> &rect);
    void SetNumberText(int number);
    int GetTextGap();
    void Grow(int height);
    void UpdateText();
    void UpdateOptions();
    void UpdateToggle();
    void UpdateNumber();
    void UpdateArrow(NamcoWorks::Grin::Standard::Button *arrow, const NamcoWorksApi::Types::nwRectT<int> &place,
                     const char *idle, const char *focused);
    void UpdateIcon();
};
