// NamcoWorks::Grin::DynamicLayout (libfmk.so, arm64): places a widget or a layer in its parent's client area from
// borders, a size in percent of the area, an anchor and a dock, whenever it is marked dirty. It keeps the layout the
// item had when attached and puts it back when it is deleted.
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorksApi/Types/Rect.h"

namespace NamcoWorks { namespace Grin {

class Widget;

class DynamicLayout : public System::Reflection::nwObject
{
public:
    enum {
        LEFT = 0x1,         // anchor and dock sides
        HCENTER = 0x2,      // anchor only
        RIGHT = 0x4,
        TOP = 0x10000,
        VCENTER = 0x20000,  // anchor only
        BOTTOM = 0x40000
    };

    System::Reflection::nwObject *m_pObject;                // 0x010: the widget or layer placed
    System::Reflection::nw_property_bool m_bUpdating;       // 0x018: while the layout is being set
    NamcoWorksApi::Types::nwRectT<int> m_AttachedLayout;    // 0x040: the item's own layout
    System::Reflection::nw_property_bool m_bReadLayout;     // 0x050: take the item's layout when attached; Yes
    System::Reflection::nw_property_bool m_bDirty;          // 0x078
    System::Reflection::nw_property_int m_nAnchor;          // 0x0a0: LEFT | TOP
    System::Reflection::nw_property_int m_nDock;            // 0x0b8: 0
    System::Reflection::nw_property_enum m_eBorderUnitType; // 0x0d0: Pixels (0), Percents (1)
    System::Reflection::nw_property_enum m_eSizeUnitType;   // 0x0f8: Pixels, Percents (of the reference side)
    System::Reflection::nw_property_enum m_eSizeUnitReferenceSide;  // 0x120: Each side (0), Width, Height; also 3 (the shorter) and 4 (the longer)
    System::Reflection::nw_property_int m_nBorderLeft;      // 0x148
    System::Reflection::nw_property_int m_nBorderRight;     // 0x160
    System::Reflection::nw_property_int m_nBorderTop;       // 0x178
    System::Reflection::nw_property_int m_nBorderBottom;    // 0x190

    static System::Reflection::ClassDesc *CD;

    DynamicLayout();
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~DynamicLayout() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    void DoAddProperties() override;

    void AttachTo(System::Reflection::nwObject *object);
    bool IsObjectValid();
    Widget *GetObjectsParent();
    NamcoWorksApi::Types::nwRectT<int> GetObjectLayout();
    void SetObjectLayout(NamcoWorksApi::Types::nwRectT<int> &layout);
    NamcoWorksApi::Types::nwRectT<int> ComputeNewLayout();
    void UpdateLayout();
    void OnParentResized();
    static void __DynamicLayout_OnParentResized(void *layout);
    void SetupOnParentResizedCallback(bool set);
    void UpdateAttachedObjectSize(int width, int height);
    bool GetDirty();
    void SetDirty();
    void SetBorder(int sides, int border);
    void SetBorderVertical(int border);
    void SetBorderHorizontal(int border);
    void SetBorderAllSides(int border);
    void SetBorderUnitType(int type);
    void SetSizeUnitType(int type);
    void SetSizeUnitReferenceSide(int side);
    void SetDock(int dock);
    void ClearDock();
    void SetDockFill();
    void SetAnchor(int anchor);
};

} }
