// CustomMenuPage (libfmk.so, arm64): the base of the game's pages: a background, zones for the logo, the text and the
// buttons, and moving between the buttons with keys. So far it has the backgrounds of the title page, the menus,
// a page of text and a pop-up, and plain buttons one below the other or, in a pop-up, side by side; the other
// backgrounds and buttons come with the pages that use them.
#pragma once
#include "Game/CustomMenuButton.h"
#include "NamcoWorks/Application/Page.h"
#include "NamcoWorks/Grin/Features.h"
#include "NamcoWorks/System/Text/TextRenderer.h"

class CustomScrollableText;

namespace NamcoWorks {
namespace Grin {
class LayeredWidget;
namespace Layers { class ImageLayer; class Layer; }
namespace Standard { class RichTextWidget; }
}
namespace System { namespace Importers { class ImageData; namespace Momonga { class MomongaSprite; } } }
}

class CustomMenuPage : public NamcoWorks::Application::Page,
                       public NamcoWorks::Grin::Features::SupportsKeyInput,
                       public NamcoWorks::Grin::Features::SupportsTrackBallInput,
                       public NamcoWorks::Grin::Features::SupportsAccelerometerInput
{
public:
    // what a key or the trackball asks for
    enum {
        INPUT_NONE = 0,
        INPUT_UP = 1,
        INPUT_DOWN = 2,
        INPUT_LEFT = 3,
        INPUT_RIGHT = 4,
        INPUT_SELECT = 5,
        INPUT_BACK = 6,
        INPUT_7 = 7             // key 0x491
    };

    // DoAction's numbers
    enum {
        ACTION_ABANDON_GAME = 1,    // and the "no" and "done" of the pages after a game
        ACTION_CONTINUE = 2,    // on to the next page
        ACTION_MAIN_MENU = 3,
        ACTION_PLAY = 4,        // the main menu's buttons
        ACTION_OPTIONS = 9,
        ACTION_HELP = 0xb,
        ACTION_PAUSE = 0xc,
        ACTION_GAME_OVER = 0xe,
        ACTION_GAME_WON = 0xf,
        ACTION_PROFILE = 0x39,
        ACTION_ACHIEVEMENTS = 0x3b,     // the profile's
        ACTION_HIGH_SCORES = 0x3c,
        ACTION_SOUND_OFF = 0x13,    // the options
        ACTION_SOUND_ON = 0x14,
        ACTION_SWIPE = 0x15,
        ACTION_JOYSTICK = 0x16,
        ACTION_JOYSTICK_LEFT = 0x41,
        ACTION_JOYSTICK_RIGHT = 0x42,
        ACTION_JOYSTICK_CENTER = 0x43,
        ACTION_SWIPE_LOW = 0x45,
        ACTION_SWIPE_MEDIUM = 0x46,
        ACTION_SWIPE_HIGH = 0x47,
        ACTION_EASY = 0x17,         // the start page
        ACTION_NORMAL = 0x18,
        ACTION_ORIGINAL = 0x19,
        ACTION_LEVEL = 0x40,
        ACTION_START_GAME = 0x44,
        ACTION_ATTRACT = 0x1a,  // the title page or the main menu, left alone
        ACTION_BACK = 0x1d,
        ACTION_72 = 0x48,       // INPUT_7
        ACTION_CONTINUE_GAME = 0x49,    // after a game
        ACTION_RETRY = 0x4a,
        ACTION_AGREE = 0x4d         // to the terms
    };

    // SetBackgroundType's kinds, 1 to 20
    enum {
        BACKGROUND_MENU = 1,        // the main menu's: a neon border with a box for the page's title at its bottom
        BACKGROUND_GAMEPLAY = 2,    // only the picture; GamePage adds the rest
        BACKGROUND_PLAIN = 3,       // a neon border without title and logo, for a page that sets its own zones
        BACKGROUND_RESULTS = 4,     // as the menu's, with a narrower box; the page sets its own zones, too
        BACKGROUND_TABLE = 5,       // as the menu's, with a table above the button
        BACKGROUND_TEXT = 6,        // as the menu's, with a text above the button
        BACKGROUND_POPUP = 7,       // a small framed box over a darkened page
        BACKGROUND_TITLE = 10       // the title page's: a neon border around the whole page
    };

    // the background and the parts of the page made on it, all children of the background
    NamcoWorks::Grin::LayeredWidget *m_pBackground;             // 0x5d8
    NamcoWorks::Grin::LayeredWidget *m_pZoneTopLeft;            // 0x5e0: null when it would be empty, as the others
    NamcoWorks::Grin::LayeredWidget *m_pZoneTopCenter;          // 0x5e8
    NamcoWorks::Grin::LayeredWidget *m_pZoneTopRight;           // 0x5f0
    NamcoWorks::Grin::LayeredWidget *m_pZoneVCenterLeft;        // 0x5f8
    NamcoWorks::Grin::LayeredWidget *m_pZoneVHCenter;           // 0x600
    NamcoWorks::Grin::LayeredWidget *m_pZoneVCenterRight;       // 0x608
    NamcoWorks::Grin::LayeredWidget *m_pZoneBottomLeft;         // 0x610
    NamcoWorks::Grin::LayeredWidget *m_pZoneBottomCenter;       // 0x618
    NamcoWorks::Grin::LayeredWidget *m_pZoneBottomRight;        // 0x620
    NamcoWorks::Grin::LayeredWidget *m_pZoneButtons;            // 0x628
    NamcoWorks::Grin::LayeredWidget *m_pZoneText;               // 0x630
    NamcoWorks::Grin::LayeredWidget *m_pZoneMenuLogo;           // 0x638: for a picture beside or below the buttons
    NamcoWorks::Grin::Standard::RichTextWidget *m_pTitle;       // 0x650
    NamcoWorks::Grin::Standard::RichTextWidget *m_pTitleShadow; // 0x658
    bool m_bSupportsAnimations;     // 0x660
    bool m_bSupportsAds;            // 0x661
    int m_nColumns;                 // 0x664: a pop-up's buttons
    int m_eBackground;              // 0x668
    NamcoWorksApi::Types::Color m_LogoColor;                    // 0x6b0: the menu logo's, which appears in a second
    long long m_nLogoTime;                                      // 0x6b8
    int m_nCurrentButton;                                       // 0x6c0: in m_Buttons; it is kept for the page's return
    int m_nCurrentButtonId;                                     // 0x6c4: in m_ButtonsById
    int m_nButtons;                                             // 0x6c8
    NamcoWorks::Grin::Widget *m_pButtonsList;                   // 0x6d0: the buttons' parent; it scrolls
    NamcoWorks::Grin::Widget *m_pButtonsArea;                   // 0x6d8: the list's parent, the part of it that shows
    NamcoWorks::Grin::Layers::Layer *m_pTextGradient;           // 0x6e0: behind the text of BACKGROUND_TEXT
    CustomScrollableText *m_pScrollableText;                    // 0x6f8: in the text's zone
    NamcoWorksApi::Types::Array<CustomMenuButtonInterface *> m_ButtonsById;     // 0x730: null for a number not used
    NamcoWorksApi::Types::Array<CustomMenuButtonInterface *> m_Buttons;         // 0x760: from the top
    bool m_bTrackballReady;         // 0x6a4: cleared by a trackball move, for half a second
    long long m_nTrackballTime;     // 0x6a8
    bool m_bBackPressed;            // 0x6cc: once in a frame
    bool m_bTextSelected;           // 0x7a0: the text, not a button, is what select acts on
    bool m_bTextHeld;               // 0x7a1: up and down scroll the text
    bool m_bResizing;               // 0x79c: OnPageLoaded is making the page again for a new size

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    CustomMenuPage();
    ~CustomMenuPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    NamcoWorks::System::Reflection::nwObject *DynamicCast(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnParentResized() override;
    void OnPageLoaded() override;
    void OnPageUnloaded() override;
    virtual void RefreshPageDisabledButtons();                          // 0x270
    virtual void DoAction(unsigned int action);                         // 0x278
    virtual void RefreshPage();                                         // 0x280
    bool OnKeyInput(int key, int character, bool pressed) override;     // 0x288
    bool OnTrackballEvent(bool pressed, float x, float y) override;     // 0x290
    bool OnAccelerometerEvent(float x, float y, float z) override;      // 0x298
    virtual void ProcessInputEvent(int input);                          // 0x2a0
    virtual void ScrollUsingInput(int amount);                          // 0x2a8
    virtual void Resume();                                              // 0x2b0
    virtual void UpdateHiddenButtonPosition();                          // 0x2b8
    virtual void HighlightFocusedArea();                                // 0x2c0: for a page of text

    void SetBackgroundType(int type, const char *title = "", int columns = 0);
    void SetCustomMenuText(const NamcoWorksApi::Types::String &key);
    void SetMenuTitleByKey(const NamcoWorksApi::Types::String &key);
    NamcoWorks::Grin::Widget *GetFirstLayeredWidgetNonNULL(NamcoWorks::Grin::LayeredWidget *widget);
    NamcoWorks::Grin::Widget *GetBackGround();
    NamcoWorks::Grin::Widget *GetZoneVHCenter();
    NamcoWorks::Grin::Widget *GetZoneButtons();
    NamcoWorks::Grin::Widget *GetZoneMenuLogo();
    NamcoWorks::Grin::Layers::Layer *GetBackgroundLayer(const char *name);
    NamcoWorks::Grin::Layers::Layer *GetBottomLogoLayer();
    NamcoWorks::Grin::Standard::RichTextWidget *GetTitleWidget();
    NamcoWorks::Grin::LayeredWidget *SetZone(NamcoWorks::Grin::LayeredWidget *zone, int x, int y, int width, int height);
    void SetAllZones(int x, int y, int width, int height, int pageWidth, int pageHeight, int border);

    void SetButtonsZone(int x, int y, int width, int height);
    void SetTextZone(int x, int y, int width, int height);
    void SetMenuLogoZone(int x, int y, int width, int height);
    void CalculateMenuLogoZone();
    void SetMenuLogo(NamcoWorks::System::Importers::ImageData *image);

    CustomMenuButton *AddSimpleMenuButton(const NamcoWorksApi::Types::String &icon, const NamcoWorksApi::Types::String &text,
                                          unsigned int action, int id, int position);
    CustomMenuButton *AddOptionsMenuButton(const NamcoWorksApi::Types::String &icon, const NamcoWorksApi::Types::String &text,
                                           const std::vector<CustomMenuButton::Option> &options, int current, int id,
                                           int position);
    CustomMenuButton *AddNumericMenuButton(const NamcoWorksApi::Types::String &icon, const NamcoWorksApi::Types::String &text,
                                           unsigned int action, int maximum, int id, int position);
    void AddButton(CustomMenuButtonInterface *button, int id, int position);
    void SetCurrentButtonFocused(bool focused);
    void SetCurrentButtonFocused(CustomMenuButtonInterface *button);
    void PerformSelectAction(int input);
    void ProcessInputEventInScrollingPage(int input, int amount);
    void ChangeCurrentMenuOption();

    static NamcoWorks::Grin::Layers::ImageLayer *AddImageLayerToWidget(NamcoWorks::Grin::LayeredWidget *widget,
        NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite, const char *module, const char *name);
    static NamcoWorks::Grin::Layers::ImageLayer *AddImageLayerToWidget(NamcoWorks::Grin::LayeredWidget *widget,
        NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite, const char *module);
    NamcoWorks::Grin::Layers::ImageLayer *AddImageLayerToBackground(
        NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite, const char *module, const char *name);
    NamcoWorks::Grin::Layers::ImageLayer *AddImageLayerToBackground(
        NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite, const char *module);
    static void AddNineGridImageLayer(NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite,
        NamcoWorks::Grin::LayeredWidget *widget, int width, int height);

    static NamcoWorks::Grin::Standard::RichTextWidget *CreateStandardRichTextWidgetWithKey(
        const NamcoWorksApi::Types::String &key, const NamcoWorksApi::Types::nwRectT<int> &rect,
        const NamcoWorksApi::Types::String &settingsKey, NamcoWorks::System::Text::TextRenderer::_ETRHALLIGN align);
    static NamcoWorks::Grin::Standard::RichTextWidget *CreateStandardRichTextWidgetWithValue(
        const NamcoWorksApi::Types::StringUTF8 &text, const NamcoWorksApi::Types::nwRectT<int> &rect,
        const NamcoWorksApi::Types::String &settingsKey, NamcoWorks::System::Text::TextRenderer::_ETRHALLIGN align);

    NamcoWorksApi::Types::nwRectT<int> GetButtonSize();
    NamcoWorksApi::Types::nwRectT<int> GetPopupButtonSize();
    int GetButtonDistance();
    int GetMenuItemsDistance();

    void SetSuportsAnimations(bool supports);
    bool DoesSuportAnimations();
    void SetSuportsAds(bool supports);
    bool DoesSuportAds();

protected:
    void FillInside(NamcoWorks::System::Importers::Momonga::MomongaSprite *grid, const char *module, const char *name,
                    int left, int top, int right, int bottom);

private:
    void ForgetWidgets();
    void MakeBackgroundPicture();
    void MakeBorder(NamcoWorks::System::Importers::Momonga::MomongaSprite *grid, int marginX, int marginTop, int marginBottom);
    void MakeTitleBackground();
    void MakePlainBackground();
    int GetResultsBoxWidth(NamcoWorks::System::Importers::Momonga::MomongaSprite *grid, int margin);
    void MakeMenuBackground(const NamcoWorksApi::Types::String &title);
    void SetMenuZones(bool wide);
    void SetTextPageZones(bool wide);
    void SetTablePageZones(bool wide);
    void MakePopupBackground(const NamcoWorksApi::Types::String &text);
    void AddPopupButton(CustomMenuButtonInterface *button, int position);
    void CheckPopupButtons();
    void GrowPopup(int height);
    static NamcoWorks::Grin::Standard::RichTextWidget *MakeTitleWidget();
    int GetButtonPositionY(int position);
    void ChangeCurrentMenuOptionId();
    bool IsButtonVisibleOnScreen(CustomMenuButtonInterface *button);
    void TryVerticalScrollIfNotVisible();
};
