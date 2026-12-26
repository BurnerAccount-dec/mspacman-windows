// MenuOptionsPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MenuOptionsPage.h"
#include "Game/CustomMenuButton.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/SoundLoader.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

using NamcoWorks::Grin::Widget;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

ClassDesc *MenuOptionsPage::CD;

// 0x3d6bf4
MenuOptionsPage::MenuOptionsPage() : m_pControl(nullptr), m_pSensitivity(nullptr), m_pPosition(nullptr)
{
}

// 0x3d6cc4
MenuOptionsPage::~MenuOptionsPage()
{
}

// 0x3d6c80
void *MenuOptionsPage::InstantiateClass()
{
    return new MenuOptionsPage();
}

// 0x2b3bc0
ClassDesc *MenuOptionsPage::GetCD()
{
    return CD;
}

// 0x364038
bool MenuOptionsPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35472c
bool MenuOptionsPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3fbed0
void MenuOptionsPage::OnPageLoaded()
{
    CreateMenu();
    CustomMenuPage::OnPageLoaded();
}

// 0x3fb804, with AddPositionButton (0x3e5e5c) and AddSensitivityButton (0x3e5bc8)
void MenuOptionsPage::CreateMenu()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    SetBackgroundType(BACKGROUND_MENU, "OPTIONS");
    AddOptionsMenuButton("key", "SOUND", {{"ON", ACTION_SOUND_ON}, {"OFF", ACTION_SOUND_OFF}}, window->GetSoundMode(), 1, 0);
    m_pControl = AddOptionsMenuButton("galaxian", "CONTROL", {{"SWIPE", ACTION_SWIPE}, {"DPAD", ACTION_JOYSTICK}},
                                      window->GetControlMode() != CONTROL_SWIPE, 2, 1);
    m_pPosition = AddOptionsMenuButton("bell", "DPAD_POSITION",
        {{"DPAD_LEFT", ACTION_JOYSTICK_LEFT}, {"DPAD_CENTER", ACTION_JOYSTICK_CENTER}, {"DPAD_RIGHT", ACTION_JOYSTICK_RIGHT}},
        window->GetJoystickPosition(), 7, THIRD_BUTTON);
    m_pSensitivity = AddOptionsMenuButton("bell", "SWIPE_SENSITIVITY",
        {{"SWIPE_LOW", ACTION_SWIPE_LOW}, {"SWIPE_MEDIUM", ACTION_SWIPE_MEDIUM}, {"SWIPE_HIGH", ACTION_SWIPE_HIGH}},
        window->GetSwipeMode(), 6, THIRD_BUTTON);
    m_nButtons = m_nButtons - 1;        // one of the two shows at a time
    AddSimpleMenuButton("inky", "BACK", ACTION_BACK, 5, 3);
    ShowJoystickPosition(window->GetControlMode() != CONTROL_SWIPE);

    CalculateMenuLogoZone();
    Widget *zone = GetZoneMenuLogo();
    SetMenuLogo(window->GetPooledImageCustomSized(ResourcesPool::IMAGE_OPTIONS_LOGO,
        zone->m_Layout.right - zone->m_Layout.left, zone->m_Layout.bottom - zone->m_Layout.top));
}

// parts of CreateMenu and DoAction in the game, with SwapHiddenActiveButton (0x2cab20): the position for the joystick,
// or else the sensitivity. The one that shows takes over the place of the other.
void MenuOptionsPage::ShowJoystickPosition(bool joystick)
{
    CustomMenuButton *shown = joystick ? m_pPosition : m_pSensitivity;
    CustomMenuButton *hidden = joystick ? m_pSensitivity : m_pPosition;
    if (m_Buttons[THIRD_BUTTON] == hidden) {
        shown->SetPosition(hidden->m_Layout.left, hidden->m_Layout.top);
        shown->SetSize(hidden->m_Layout.right - hidden->m_Layout.left, hidden->m_Layout.bottom - hidden->m_Layout.top);
        shown->RefreshButton();
    }
    m_Buttons[THIRD_BUTTON] = shown;
    shown->Enable(true);
    shown->Show(true);
    hidden->Disable();
    hidden->Show(false);
}

// 0x3d206c: each option takes effect at once; the window saves them when the game ends or is put away
void MenuOptionsPage::DoAction(unsigned int action)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    switch (action) {
    case ACTION_SOUND_ON:
        window->SetSoundMode(0);
        break;
    case ACTION_SOUND_OFF:
        window->SetSoundMode(1);
        SoundLoader::GetInstance()->StopAllSounds();
        break;
    case ACTION_SWIPE:
        window->SetControlMode(CONTROL_SWIPE);
        ShowJoystickPosition(false);
        break;
    case ACTION_JOYSTICK:
        window->SetControlMode(CONTROL_JOYSTICK + window->GetJoystickPosition());
        ShowJoystickPosition(true);
        break;
    case ACTION_JOYSTICK_LEFT:
    case ACTION_JOYSTICK_CENTER:
    case ACTION_JOYSTICK_RIGHT: {
        int position = action == ACTION_JOYSTICK_LEFT ? 0 : action == ACTION_JOYSTICK_CENTER ? 1 : 2;
        window->SetControlMode(CONTROL_JOYSTICK + position);
        window->SetJoystickPosition(position);
        break;
    }
    case ACTION_SWIPE_LOW:
    case ACTION_SWIPE_MEDIUM:
    case ACTION_SWIPE_HIGH:
        window->SetSwipeMode((int)action - ACTION_SWIPE_LOW);
        break;
    case ACTION_BACK:
        window->GetGameInstance()->DoBackFromPage(this, false);
        break;
    }
}
