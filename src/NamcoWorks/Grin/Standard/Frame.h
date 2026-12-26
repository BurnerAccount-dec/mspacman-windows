// NamcoWorks::Grin::Standard::Frame (libfmk.so, arm64): a plain panel drawn as the appearance's frame, 5 pixels larger
// than the widget all round, behind its children.
#pragma once
#include "NamcoWorks/Grin/Widget.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

class Frame : public Widget
{
public:
    static System::Reflection::ClassDesc *CD;

    Frame(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Frame() override;
    NamcoWorksApi::Types::String GetDescription() override;
    int OnUpdate(long long ticks) override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPrePaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnResize() override;
};

} } }
