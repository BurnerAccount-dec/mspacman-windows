#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

namespace NamcoWorks { namespace System { namespace Resources {

using NamcoWorksApi::Types::String;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;

ClassDesc *ResourceData::CD;

// 0x3853ec: the file descriptor's storage is set to 4, which no storage means
ResourceData::ResourceData()
{
    m_pData = nullptr;
    m_FileDescriptor.m_eStorage = 4;
    m_nDataSize = 0;
    m_bChanged = false;
    DoAddProperties();
}

// 0x35f2dc
ResourceData::~ResourceData()
{
    if (m_pData != nullptr) {
        delete[] m_pData;   // the game freed the new[] buffer with operator delete
        m_pData = nullptr;
    }
}

// 0x3855a8
void *ResourceData::InstantiateClass()
{
    return new ResourceData();
}

// 0x2b3028
ClassDesc *ResourceData::GetCD()
{
    return CD;
}

// 0x360a18
bool ResourceData::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3581c0
bool ResourceData::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32f774
String ResourceData::GetDescription()
{
    if (m_sSource.m_sValue.Length() == 0)
        return String("GenericResourceData");
    return String(m_sSource.m_sValue);
}

// 0x385388
void ResourceData::DoAddProperties()
{
    nwObject::DoAddProperties();
    m_iIdentifier.SetReadOnly(true);
    AddProperty("id", "m_iIdentifier", &m_iIdentifier);
    AddProperty("Source", "m_sSource", &m_sSource);
}

// 0x30e088
void ResourceData::MarkAsChanged()
{
    m_bChanged = true;
}

// 0x30e2ec: tells once
bool ResourceData::HasChanged()
{
    bool changed = m_bChanged;
    m_bChanged = false;
    return changed;
}

} } }
