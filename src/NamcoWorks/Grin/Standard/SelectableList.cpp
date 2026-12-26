// NamcoWorks::Grin::Standard::SelectableList, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Standard/SelectableList.h"

namespace NamcoWorks { namespace Grin { namespace Standard {

System::Reflection::ClassDesc *SelectableList::CD;

// 0x317254: the first item with the ID
SelectableList::SelectableItem *SelectableList::GetItem(nwUID &uid)
{
    for (int i = 0; i < m_Items.m_nCount; i++) {
        SelectableItem *item = m_Items[i];
        if (item->m_uidName.Equals(uid.c_str())) {
            return item;
        }
    }
    return nullptr;
}

} } }
