// NamcoWorks::Grin::Standard::SizeWidget (libfmk.so, arm64): the small handle a window gets for resizing it (style 0,
// in its bottom right corner) or moving it (style 1, by its top right corner). Dragging it resizes or moves the window.
#pragma once
#include "NamcoWorks/Grin/Widget.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

class SizeWidget : public Widget
{
public:
    static System::Reflection::ClassDesc *CD;

    SizeWidget(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~SizeWidget() override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
};

} } }
