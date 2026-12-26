// NamcoWorks::Grin::nwUID (libfmk.so, arm64): the ID of a Grin item, a string property. Every ID set is also kept
// in a list of all the IDs, and the item's identifier is its position there.
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"

namespace NamcoWorks { namespace Grin {

class nwUID : public System::Reflection::nw_property_string
{
public:
    long long m_iIdentifier;    // 0x48: the ID's position in m_pGlobalUIDs, -1 until it is set

    static NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> m_pGlobalUIDs;

    nwUID();
    ~nwUID() override;
    void FromString(const char *text) override;

    void CreateFrom(const char *text);
    void Set(const char *text);
    void CopyStringID(const char *text);
    void GenerateHash();
    void GenerateIdentifier();
    bool IsSet();
    bool Equals(const char *text);
    bool HasPrefix(const char *prefix);
    nwUID &operator=(const char *text);
};

} }
