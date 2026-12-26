// NamcoWorks::Grin::Standard::SelectableList (libfmk.so, arm64): a list of items to pick from, as menus use. Only the
// items and the item search the desktop makes are rewritten so far; the class comes with the standard widgets.
#pragma once
#include "NamcoWorks/Grin/Widget.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

class SelectableList : public Widget
{
public:
    class SelectableItem : public System::Reflection::nwObject
    {
    public:
        nwUID m_uidName;        // 0x118
        void *m_pData;          // 0x168: what the item stands for
    };

    NamcoWorksApi::Types::Array<SelectableItem *> m_Items;  // 0x570

    static System::Reflection::ClassDesc *CD;

    SelectableItem *GetItem(nwUID &uid);
};

} } }
