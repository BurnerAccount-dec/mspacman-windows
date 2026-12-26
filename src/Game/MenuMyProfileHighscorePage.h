// MenuMyProfileHighscorePage (libfmk.so, arm64): a table of the best score of each difficulty.
#pragma once
#include "Game/CustomMenuPage.h"

class MenuMyProfileHighscorePage : public CustomMenuPage
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MenuMyProfileHighscorePage();
    ~MenuMyProfileHighscorePage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void DoAction(unsigned int action) override;

private:
    void CreateMenu();
    void AddTableRow(NamcoWorks::Grin::Widget *parent, const char *name, const NamcoWorksApi::Types::StringUTF8 &value, int x, int y, int columnWidth, int height,
                     bool header);
};
