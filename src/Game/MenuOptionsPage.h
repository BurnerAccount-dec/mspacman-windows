// MenuOptionsPage (libfmk.so, arm64): the sound effects, and how Ms. Pac-Man is steered: by swiping, with how far a
// finger has to move, or with a joystick, and where on the screen that is.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuOptionsPage : public CustomMenuPage
{
public:
    CustomMenuButton *m_pControl;       // 0x7d0
    CustomMenuButton *m_pSensitivity;   // the game finds these three by their numbers
    CustomMenuButton *m_pPosition;

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuOptionsPage();
    ~MenuOptionsPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    enum { THIRD_BUTTON = 2 };      // the place in m_Buttons the sensitivity and the position share

    void CreateMenu();
    void ShowJoystickPosition(bool joystick);
};
