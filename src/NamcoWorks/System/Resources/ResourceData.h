// NamcoWorks::System::Resources::ResourceData (0x150 bytes): what an importer made of a file
#pragma once
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/Reflection/nwObject.h"

namespace NamcoWorks { namespace System { namespace Resources {

class ResourceData : public Reflection::nwObject
{
public:
    bool m_bChanged;                            // 0x0a
    unsigned char *m_pData;                     // 0x10: the file's bytes (RawImporter)
    long long m_nDataSize;                      // 0x18
    IO::FileDescriptor m_FileDescriptor;        // 0x20
    Reflection::nw_property_int m_iIdentifier;  // 0xf0: "id", read only
    Reflection::nw_property_resource m_sSource; // 0x108: "Source", the file's folder and name

    static Reflection::ClassDesc *CD;

    ResourceData();
    ~ResourceData() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    void DoAddProperties() override;

    void MarkAsChanged();
    bool HasChanged();
};

} } }
