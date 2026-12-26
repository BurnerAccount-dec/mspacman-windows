// AchievementsWidget (libfmk.so, arm64): the box that tells that an achievement was reached, over the page on screen. (The game
// has one that it fills again; here each has its own.)
#pragma once
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorksApi/Types/StringUTF8.h"

class AchievementsWidget : public NamcoWorks::Grin::LayeredWidget
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    explicit AchievementsWidget(const NamcoWorksApi::Types::StringUTF8 &name);
    ~AchievementsWidget() override;
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
};
