// MenuHelpPage (libfmk.so, arm64): the rules, the controls and the notices in one long text, above a button back. With
// keys, select takes hold of the text and lets go of it, and up and down scroll it meanwhile.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuHelpPage : public CustomMenuPage
{
public:
    int m_nScrollSpeed;     // 0x7c0: of a key, for the page's height

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuHelpPage();
    ~MenuHelpPage() override;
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
    void ReplaceHelpSpecialWords();
    void CreateMenu();
};
