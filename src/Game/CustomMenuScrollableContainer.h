// CustomMenuScrollableContainer (libfmk.so, arm64): the list a menu page's buttons are in, which scrolls when they do
// not fit; and CustomMenuTextAppearance, the look that gives it its scroll bar.
#pragma once
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/Widget.h"

class CustomMenuTextAppearance : public NamcoWorks::Grin::Appearance
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void DrawScrollBarVertical(NamcoWorks::System::Rendering::Renderer *renderer, int x, int y, int height, int position,
                               int size, StyleFlags_t flags) override;
    int GetScrollBarSize() override;
    bool AutoHideScrollBar() override;
    static int GetCustomScrollBarSize();
};

class CustomMenuScrollableContainer : public NamcoWorks::Grin::Widget
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    CustomMenuScrollableContainer();
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
};
