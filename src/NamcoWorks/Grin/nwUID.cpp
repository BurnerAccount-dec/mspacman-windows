// NamcoWorks::Grin::nwUID, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/nwUID.h"
#include <string.h>

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;

Array<String> nwUID::m_pGlobalUIDs;     // 0x5be160

// 0x339240
nwUID::nwUID()
{
    m_iIdentifier = -1;
}

// 0x39df44: the first ID in the list with the same text goes, whichever item it was for
nwUID::~nwUID()
{
    int index = m_pGlobalUIDs.Find(m_sValue);
    if (index > -1) {
        m_pGlobalUIDs.RemoveAt(index, 1);
    }
}

// 0x37fc40: an empty text takes the owner's class name; the text is then made an ID (String::FormatID)
void nwUID::CreateFrom(const char *text)
{
    String id(text);
    if (id.Length() == 0) {
        System::Reflection::nwObject *owner = GetOwner();
        if (owner != nullptr) {
            id = owner->GetCD()->m_sName;
        }
    }
    id.FormatID();
    Set(id.c_str());
}

// 0x37feb8: the same as CreateFrom
void nwUID::FromString(const char *text)
{
    String id(text);
    if (id.Length() == 0) {
        System::Reflection::nwObject *owner = GetOwner();
        if (owner != nullptr) {
            id = owner->GetCD()->m_sName;
        }
    }
    id.FormatID();
    Set(id.c_str());
}

// 0x37fe98
nwUID &nwUID::operator=(const char *text)
{
    CreateFrom(text);
    return *this;
}

// 0x37e6dc
void nwUID::Set(const char *text)
{
    m_iIdentifier = -1;
    CopyStringID(text);
}

// 0x37e640: always invalidates, even when the text is the same
void nwUID::CopyStringID(const char *text)
{
    m_sValue = String(text);
    Invalidate();
    GenerateHash();
    GenerateIdentifier();
}

// 0x2dc85c: does nothing
void nwUID::GenerateHash()
{
}

// 0x37e5ac: the position of the first ID with the same text, or a new one at the end of the list
void nwUID::GenerateIdentifier()
{
    for (int i = 0; i < m_pGlobalUIDs.m_nCount; i++) {
        if (m_pGlobalUIDs[i].Equals(m_sValue)) {
            m_iIdentifier = i;
            return;
        }
    }
    m_pGlobalUIDs.Add(m_sValue);
    m_iIdentifier = m_pGlobalUIDs.m_nCount - 1;
}

// 0x2dc8e0
bool nwUID::IsSet()
{
    return m_sValue.Length() > 0;
}

// 0x316db8: a null text is only checked against a non-empty ID; with an empty one it is read, as in the game
bool nwUID::Equals(const char *text)
{
    if (text == nullptr && m_sValue.Length() != 0) {
        return false;
    }
    int length = (int)strlen(text);
    if (m_sValue.Length() != length) {
        return false;
    }
    return m_sValue.Equals(text);
}

// 0x2dc860: where the prefix is first found in the ID must be its start
bool nwUID::HasPrefix(const char *prefix)
{
    if (!m_sValue.IsEmpty() && prefix != nullptr) {
        int length = m_sValue.Length();
        if ((int)strlen(prefix) <= length) {
            return strstr(m_sValue.c_str(), prefix) == m_sValue.c_str();
        }
    }
    return false;
}

} }
