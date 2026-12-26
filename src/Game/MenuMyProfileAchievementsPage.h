// MenuMyProfileAchievementsPage (libfmk.so, arm64): all achievements in a list, those not reached yet with a lock and without their names.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuMyProfileAchievementsPage : public CustomMenuPage
{
public:
    int m_nScrollSpeed;     // 0x828: half a box

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuMyProfileAchievementsPage();
    ~MenuMyProfileAchievementsPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;
    void ProcessInputEvent(int input) override;
    void ScrollUsingInput(int amount) override;
    void HighlightFocusedArea() override;

private:
    void CreateMenu();
    void AddAchievements();
    int GetModifiedButtonDistance(int height);
};
