// NamcoWorks::Grin::DynamicLayout, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/DynamicLayout.h"
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/Grin/Layers/Layer.h"

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using System::Events::EventHandlerClass;
using System::Events::EventHandlers;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;
using System::Reflection::nwObject;

ClassDesc *DynamicLayout::CD;

// 0x389554
DynamicLayout::DynamicLayout()
{
    m_AttachedLayout.bottom = 0;
    m_AttachedLayout.right = 0;
    m_AttachedLayout.top = 0;
    m_AttachedLayout.left = 0;
    m_pObject = nullptr;
    m_bUpdating = false;
    m_AttachedLayout.left = 0;
    m_AttachedLayout.top = 0;
    m_AttachedLayout.right = 0;
    m_AttachedLayout.bottom = 0;
    m_bDirty = false;
    m_bReadLayout = true;
    m_nAnchor = 0x10001;
    m_nDock = 0;
    int zero = 0, one = 1, two = 2;
    m_eBorderUnitType.SetItemNames("Pixels;Percents");
    m_eBorderUnitType.SetItemValues(zero, one);
    m_eBorderUnitType = 0;
    m_eSizeUnitType.SetItemNames("Pixels;Percents");
    m_eSizeUnitType.SetItemValues(zero, one);
    m_eSizeUnitType = 0;
    m_eSizeUnitReferenceSide.SetItemNames("Each side;Width;Height");
    m_eSizeUnitReferenceSide.SetItemValues(zero, one, two);
    m_eSizeUnitReferenceSide = 0;
    m_nBorderLeft = 0;
    m_nBorderRight = 0;
    m_nBorderTop = 0;
    m_nBorderBottom = 0;
    DynamicLayout::DoAddProperties();
}

// 0x394594
void *DynamicLayout::InstantiateClass()
{
    return new DynamicLayout();
}

// 0x2b383c
ClassDesc *DynamicLayout::GetCD()
{
    return CD;
}

// 0x36334c
bool DynamicLayout::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358958
bool DynamicLayout::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x391610: the item gets back the layout it had when attached
DynamicLayout::~DynamicLayout()
{
    if (m_pObject != nullptr) {
        SetObjectLayout(m_AttachedLayout);
    }
    SetupOnParentResizedCallback(false);
}

// 0x3360c8: the dock and anchor sides, "none" for none
String DynamicLayout::GetDescription()
{
    String text;
    if (((int)m_nDock & LEFT) != 0) text += String("DOCK_LEFT;");
    if (((unsigned int)(int)m_nDock >> 2 & 1) != 0) text += String("DOCK_RIGHT;");
    if (((unsigned int)(int)m_nDock >> 0x10 & 1) != 0) text += String("DOCK_TOP;");
    if (((unsigned int)(int)m_nDock >> 0x12 & 1) != 0) text += String("DOCK_BOTTOM;");
    if (((int)m_nAnchor & LEFT) != 0) text += String("ANCHOR_LEFT;");
    if (((unsigned int)(int)m_nAnchor >> 2 & 1) != 0) text += String("ANCHOR_RIGHT;");
    if (((unsigned int)(int)m_nAnchor >> 1 & 1) != 0) text += String("ANCHOR_HCENTER;");
    if (((unsigned int)(int)m_nAnchor >> 0x10 & 1) != 0) text += String("ANCHOR_TOP;");
    if (((unsigned int)(int)m_nAnchor >> 0x12 & 1) != 0) text += String("ANCHOR_BOTTOM;");
    if (((unsigned int)(int)m_nAnchor >> 0x11 & 1) != 0) text += String("ANCHOR_VCENTER;");
    if (text.Length() == 0) {
        text = String("none");
    }
    return text;
}

// 0x3918cc: whatever changed, the layout is set again if it is dirty
void DynamicLayout::OnPropertyChanged(nw_property *)
{
    UpdateLayout();
}

// 0x389440
void DynamicLayout::DoAddProperties()
{
    nwObject::DoAddProperties();
    AddCategory("Dynamic layout");
    AddProperty("Border left", "m_nBorderLeft", &m_nBorderLeft);
    AddProperty("Border right", "m_nBorderRight", &m_nBorderRight);
    AddProperty("Border top", "m_nBorderTop", &m_nBorderTop);
    AddProperty("Border bottom", "m_nBorderBottom", &m_nBorderBottom);
    AddCategory("Units");
    AddProperty("Units", "m_eBorderUnitType", &m_eBorderUnitType);
    AddCategory("Alignment");
    AddProperty("Anchor", "m_nAnchor", &m_nAnchor);
    AddProperty("Dock", "m_nDock", &m_nDock);
}

// 0x33a6fc: a new item's layout is taken as its own. The callback on the old parent is not removed: the item is
// cleared before the removal, so the old parent is not found.
void DynamicLayout::AttachTo(nwObject *object)
{
    if (m_pObject != object) {
        m_bReadLayout = true;
    }
    m_pObject = nullptr;
    SetupOnParentResizedCallback(false);
    m_pObject = object;
    SetupOnParentResizedCallback(true);
    if ((bool)m_bReadLayout) {
        m_AttachedLayout = GetObjectLayout();
    }
    m_bDirty = true;
}

// 0x2dbb34
bool DynamicLayout::IsObjectValid()
{
    if (m_pObject == nullptr) {
        return false;
    }
    if (m_pObject->IsKindOf(Widget::CD)) {
        return true;
    }
    return m_pObject->IsKindOf(Layers::Layer::CD);
}

// 0x2dcfe4: a widget's parent, or a layer's owner
Widget *DynamicLayout::GetObjectsParent()
{
    if (m_pObject == nullptr) {
        return nullptr;
    }
    if (m_pObject->IsKindOf(Widget::CD)) {
        return (Widget *)((Widget *)m_pObject)->GetParent();
    }
    return (Widget *)((Layers::Layer *)m_pObject)->GetOwner();
}

// 0x319ccc
nwRectT<int> DynamicLayout::GetObjectLayout()
{
    nwRectT<int> layout;
    layout.top = 0;
    layout.left = 0;
    layout.bottom = 0;
    layout.right = 0;
    nwRectT<int> found;
    if (!m_pObject->IsKindOf(Widget::CD)) {
        found = ((Layers::Layer *)m_pObject)->GetLayout();
    } else {
        found = ((Widget *)m_pObject)->GetLayout(nullptr);
    }
    layout = found;
    return layout;
}

// 0x39159c: the attached layout is not taken again after this
void DynamicLayout::SetObjectLayout(nwRectT<int> &layout)
{
    if (!m_pObject->IsKindOf(Widget::CD)) {
        ((Layers::Layer *)m_pObject)->SetLayout(layout);
    } else {
        ((Widget *)m_pObject)->SetLayout(layout);
    }
    m_bReadLayout = false;
}

// 0x318bfc: from the attached layout: sized in percent of the area if asked, moved to the area inside the borders,
// then anchored on each axis, then docked
nwRectT<int> DynamicLayout::ComputeNewLayout()
{
    nwRectT<int> result;
    result.Set(m_AttachedLayout);
    if (GetObjectsParent() == nullptr) {
        return result;
    }
    nwRectT<int> area = GetObjectsParent()->GetClientRect();
    int y = 0;
    area.MoveTo(0, y);
    if ((int)m_eSizeUnitType == 1) {
        int width = area.right - area.left;
        int top = area.top;
        int bottom = area.bottom;
        int side = width;
        if ((int)m_eSizeUnitReferenceSide != 1) {
            side = bottom - top;
            if ((int)m_eSizeUnitReferenceSide == 2) {
                width = side;
            } else if ((int)m_eSizeUnitReferenceSide == 3) {
                if (width < side) {
                    side = width;
                } else {
                    width = side;
                }
            } else if ((int)m_eSizeUnitReferenceSide == 4) {
                if (width > side) {
                    side = width;
                } else {
                    width = side;
                }
            }
        }
        result.right = result.left + ((m_AttachedLayout.right - m_AttachedLayout.left) * width) / 100;
        result.bottom = result.top + ((m_AttachedLayout.bottom - m_AttachedLayout.top) * side) / 100;
    }
    int left = (int)m_nBorderLeft;
    int right = (int)m_nBorderRight;
    int top = (int)m_nBorderTop;
    int bottom = (int)m_nBorderBottom;
    if ((int)m_eBorderUnitType == 1) {
        int width = area.right - area.left;
        int height = area.bottom - area.top;
        left = (left * width) / 100;
        right = (right * width) / 100;
        top = (top * height) / 100;
        bottom = (bottom * height) / 100;
    }
    y = area.top + top;
    area.MoveTo(left + area.left, y);
    y = area.top;
    area.bottom = area.top + (((area.bottom - area.top) - top) - bottom);
    area.right = area.left + (((area.right - area.left) - left) - right);
    result.MoveTo(area.left, y);

    int anchor = (int)m_nAnchor;
    if ((anchor & (LEFT | RIGHT)) == (LEFT | RIGHT)) {
        result.left = area.left;
        result.right = area.right;
    } else if (((int)m_nAnchor & HCENTER) != 0) {
        int width = result.right - result.left;
        int left2 = result.left + ((area.right - area.left) - width) / 2;
        result.left = left2;
        result.right = left2 + width;
    } else if (((int)m_nAnchor & RIGHT) != 0) {
        int width = result.right - result.left;
        int right2 = result.left + (area.right - area.left);
        result.left = right2 - width;
        result.right = right2;
    } else {
        int width = result.right - result.left;
        result.left = area.left;
        result.right = area.left + width;
    }
    if (((int)m_nAnchor & (TOP | BOTTOM)) == (TOP | BOTTOM)) {
        result.top = area.top;
        result.bottom = area.bottom;
    } else if (((int)m_nAnchor & VCENTER) != 0) {
        int height = result.bottom - result.top;
        int top2 = result.top + ((area.bottom - area.top) - height) / 2;
        result.top = top2;
        result.bottom = top2 + height;
    } else if (((int)m_nAnchor & BOTTOM) != 0) {
        int height = result.bottom - result.top;
        int bottom2 = result.top + (area.bottom - area.top);
        result.top = bottom2 - height;
        result.bottom = bottom2;
    } else {
        int height = result.bottom - result.top;
        result.top = area.top;
        result.bottom = area.top + height;
    }

    if (((int)m_nDock & (LEFT | RIGHT | TOP | BOTTOM)) == (LEFT | RIGHT | TOP | BOTTOM)) {
        result.Set(area);
    } else if (((int)m_nDock & LEFT) != 0) {
        y = result.top;
        result.MoveTo(area.left, y);
        result.top = area.top;
        result.bottom = area.bottom;
    } else if (((int)m_nDock & RIGHT) != 0) {
        y = result.top;
        result.MoveTo(area.right - (result.right - result.left), y);
        result.top = area.top;
        result.bottom = area.bottom;
    } else if (((int)m_nDock & TOP) != 0) {
        y = area.top;
        result.MoveTo(result.left, y);
        result.left = area.left;
        result.right = area.right;
    } else if (((int)m_nDock & BOTTOM) != 0) {
        y = area.bottom - (result.bottom - result.top);
        result.MoveTo(result.left, y);
        result.left = area.left;
        result.right = area.right;
    }
    return result;
}

// 0x391830: only when dirty, and not while it is already setting the layout
void DynamicLayout::UpdateLayout()
{
    if ((bool)m_bDirty && !(bool)m_bUpdating) {
        m_bUpdating = true;
        nwRectT<int> layout = ComputeNewLayout();
        SetObjectLayout(layout);
        m_bUpdating = false;
        m_bDirty = false;
    }
}

// 0x3918c4: the same as UpdateLayout, so a parent's resizing changes nothing unless the layout is dirty
void DynamicLayout::OnParentResized()
{
    UpdateLayout();
}

// 0x3918c8
void DynamicLayout::__DynamicLayout_OnParentResized(void *layout)
{
    ((DynamicLayout *)layout)->OnParentResized();
}

// 0x33a62c: on the parent's resize handlers (any earlier one for this layout is taken off first)
void DynamicLayout::SetupOnParentResizedCallback(bool set)
{
    Widget *parent = GetObjectsParent();
    if (parent == nullptr) {
        return;
    }
    EventHandlers &handlers = parent->m_OnResize;
    if (set) {
        EventHandlerClass *handler = new EventHandlerClass();
        handler->SetNull();
        handler->m_pObject = this;
        handler->m_pfnHandle = __DynamicLayout_OnParentResized;
        handlers -= handler;
        handler = new EventHandlerClass();
        handler->SetNull();
        handler->m_pObject = this;
        handler->m_pfnHandle = __DynamicLayout_OnParentResized;
        handlers += handler;
        return;
    }
    EventHandlerClass *handler = new EventHandlerClass();
    handler->SetNull();
    handler->m_pObject = this;
    handler->m_pfnHandle = __DynamicLayout_OnParentResized;
    handlers -= handler;
}

// 0x2f5c34: while the layout is not being set, the item's new size becomes its attached size
void DynamicLayout::UpdateAttachedObjectSize(int width, int height)
{
    if (!(bool)m_bUpdating) {
        m_AttachedLayout.right = m_AttachedLayout.left + width;
        m_AttachedLayout.bottom = m_AttachedLayout.top + height;
    }
}

// 0x2f59ac
bool DynamicLayout::GetDirty()
{
    return (bool)m_bDirty;
}

// 0x2f657c
void DynamicLayout::SetDirty()
{
    m_bDirty = true;
}

// 0x2f63f8: the sides given by LEFT, RIGHT, TOP and BOTTOM
void DynamicLayout::SetBorder(int sides, int border)
{
    if ((sides & 1U) != 0) {
        m_nBorderLeft = border;
    }
    if (((unsigned int)sides >> 2 & 1) != 0) {
        m_nBorderRight = border;
    }
    if (((unsigned int)sides >> 0x10 & 1) != 0) {
        m_nBorderTop = border;
    }
    if (((unsigned int)sides >> 0x12 & 1) != 0) {
        m_nBorderBottom = border;
    }
    m_bDirty = true;
}

// 0x2f6468: top and bottom
void DynamicLayout::SetBorderVertical(int border)
{
    m_nBorderTop = border;
    m_nBorderBottom = border;
    m_bDirty = true;
}

// 0x2f64a8: left and right
void DynamicLayout::SetBorderHorizontal(int border)
{
    m_nBorderLeft = border;
    m_nBorderRight = border;
    m_bDirty = true;
}

// 0x2f64e8
void DynamicLayout::SetBorderAllSides(int border)
{
    SetBorderVertical(border);
    SetBorderHorizontal(border);
}

// 0x322908
void DynamicLayout::SetBorderUnitType(int type)
{
    m_eBorderUnitType = type;
    m_bDirty = true;
}

// 0x3228b8
void DynamicLayout::SetSizeUnitType(int type)
{
    m_eSizeUnitType = type;
    m_bDirty = true;
}

// 0x3228e0
void DynamicLayout::SetSizeUnitReferenceSide(int side)
{
    m_eSizeUnitReferenceSide = side;
    m_bDirty = true;
}

// 0x2f6518
void DynamicLayout::SetDock(int dock)
{
    m_nDock = dock;
    m_bDirty = true;
}

// 0x2f6540
void DynamicLayout::ClearDock()
{
    SetDock(0);
}

// 0x2f6548
void DynamicLayout::SetDockFill()
{
    SetDock(LEFT | RIGHT | TOP | BOTTOM);
}

// 0x2f6554
void DynamicLayout::SetAnchor(int anchor)
{
    m_nAnchor = anchor;
    m_bDirty = true;
}

} }
