// CustomMenuScrollableContainer and CustomMenuTextAppearance, from libfmk.so (arm64). Addresses are Ghidra's (image
// base 0x100000).
#include "Game/CustomMenuScrollableContainer.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Rendering/Renderer.h"

using NamcoWorks::System::Configuration::DeviceProfile;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Color;

ClassDesc *CustomMenuTextAppearance::CD;
ClassDesc *CustomMenuScrollableContainer::CD;

// 0x35e2c4
void *CustomMenuTextAppearance::InstantiateClass()
{
    return new CustomMenuTextAppearance();
}

// 0x2b397c
ClassDesc *CustomMenuTextAppearance::GetCD()
{
    return CD;
}

// 0x364740
bool CustomMenuTextAppearance::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358c70
bool CustomMenuTextAppearance::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x40ef04: a dark blue bar with an orange thumb, a quarter of the scroll bar's size wide. The thumb gets shorter when
// the list is pulled past an end, down to an eighth. (The game keeps the colours in variables, always set to these.)
void CustomMenuTextAppearance::DrawScrollBarVertical(Renderer *renderer, int x, int y, int height, int position, int size,
                                                     StyleFlags_t)
{
    int width = GetScrollBarSize() / 4;
    int shortest = size / 8;
    int length = size;
    int top = position;
    if (position < y) {
        top = y;
        length = size - (y - position) * 2;
        if (length < shortest)
            length = shortest;
    }
    if (height < position + size) {
        length = length - (position + size - height) * 2;
        if (length < shortest)
            length = shortest;
        top = height - length;
    }
    renderer->PushColor();
    renderer->SetColor(Color((int)0xff00143b));
    renderer->FillRect(x + width, y, width, height);
    renderer->SetColor(Color((int)0xffffae00));
    renderer->FillRect(x + width, top, width, length);
    renderer->PopColor();
}

// 0x2ca9e4
int CustomMenuTextAppearance::GetScrollBarSize()
{
    return GetCustomScrollBarSize();
}

// 0x2b45b8
bool CustomMenuTextAppearance::AutoHideScrollBar()
{
    return false;
}

// 0x2ca964
int CustomMenuTextAppearance::GetCustomScrollBarSize()
{
    int side = DeviceProfile::m_nScreenWidth;
    if (DeviceProfile::m_nScreenHeight <= side)
        side = DeviceProfile::m_nScreenHeight;
    return (side / 150 + 1) * 4;
}

// 0x3b1d2c: every list shares one appearance, which the window keeps
CustomMenuScrollableContainer::CustomMenuScrollableContainer() : Widget("Widget")
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    if (window->m_pListAppearance == nullptr)
        window->m_pListAppearance = new CustomMenuTextAppearance();
    SetAppearance(window->m_pListAppearance);
}

// 0x3b1dd0
void *CustomMenuScrollableContainer::InstantiateClass()
{
    return new CustomMenuScrollableContainer();
}

// 0x2b398c
ClassDesc *CustomMenuScrollableContainer::GetCD()
{
    return CD;
}

// 0x36477c
bool CustomMenuScrollableContainer::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3559f0
bool CustomMenuScrollableContainer::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}
