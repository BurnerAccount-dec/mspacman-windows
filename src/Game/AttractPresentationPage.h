// AttractPresentationPage (libfmk.so, arm64): when the title page or the main menu is left alone, shows who is who, and then the game playing by itself.
#pragma once
#include "Game/CustomMenuPage.h"

class AttractPresentationPage : public CustomMenuPage
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    AttractPresentationPage();
    ~AttractPresentationPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnPageLoaded() override;
    void OnPostPaint(NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::Grin::Appearance *appearance) override;
    void ProcessInputEvent(int input) override;
    void DoAction(unsigned int action) override;
    void Leave();

private:
    long long m_nTime;      // 0x7c8
    bool m_bFirstUpdate;    // 0x7d0: its time is not counted
    int m_nWidth;           // 0x7f0: of the black part
    int m_nLeft;            // 0x7f4
    bool m_bOver;           // it leads to another page already
};
