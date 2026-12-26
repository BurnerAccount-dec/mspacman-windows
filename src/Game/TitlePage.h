// TitlePage (libfmk.so, arm64): the game's logo in a neon border, with the copyright and a blinking "tap screen to
// start". A touch, or the select key, goes on to the main menu.
#pragma once
#include "Game/CustomMenuPage.h"

class TitlePage : public CustomMenuPage
{
public:
    NamcoWorks::Grin::Standard::RichTextWidget *m_pContinue;    // 0x7c0: shown for a second, hidden for a second
    long long m_nTime;                                          // 0x7c8: since the page came up or was last used
    bool m_bFirstUpdate;                                        // 0x7d0: its time is not counted

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    TitlePage();
    ~TitlePage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    NamcoWorks::Grin::Standard::RichTextWidget *MakeContinueText(const NamcoWorksApi::Types::nwRectT<int> &rect);
};
