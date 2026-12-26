#include "NamcoWorks/System/Resources/ResourceInfo.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/IO/Paths.h"

namespace NamcoWorks { namespace System { namespace Resources {

using NamcoWorksApi::Types::String;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;
using IO::Paths;

ClassDesc *ResourceProperty::CD;
ClassDesc *IntResourceProperty::CD;
ClassDesc *StringResourceProperty::CD;
ClassDesc *QualityInfo::CD;
ClassDesc *ResourceInfo::CD;

// ---------------------------------------------------------------- ResourceProperty

// 0x35cf50: the type is left unset by the game until SetPropertyType
ResourceProperty::ResourceProperty()
{
    m_ePropertyType = 0;
}

// 0x35f63c
ResourceProperty::~ResourceProperty()
{
}

// 0x35cfc0
void *ResourceProperty::InstantiateClass()
{
    return new ResourceProperty();
}

// 0x2b8e64
ClassDesc *ResourceProperty::GetCD()
{
    return CD;
}

// 0x360964
bool ResourceProperty::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357e60
bool ResourceProperty::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32f7f8: the class name
String ResourceProperty::GetDescription()
{
    return String(GetCD()->m_sName);
}

// 0x2b8e98
void ResourceProperty::SetPropertyType(int type)
{
    m_ePropertyType = type;
}

// 0x2b8ea0
int ResourceProperty::GetPropertyType()
{
    return m_ePropertyType;
}

// 0x2b8e94
void ResourceProperty::SetValue(void *)
{
}

// 0x2b8ea8
void *ResourceProperty::GetValue()
{
    return nullptr;
}

// ---------------------------------------------------------------- IntResourceProperty

// 0x35d004: the value is left unset by the game until SetValue
IntResourceProperty::IntResourceProperty()
{
    m_iValue = 0;
}

// 0x35f670
IntResourceProperty::~IntResourceProperty()
{
}

// 0x35cf7c
void *IntResourceProperty::InstantiateClass()
{
    return new IntResourceProperty();
}

// 0x2b8e74
ClassDesc *IntResourceProperty::GetCD()
{
    return CD;
}

// 0x360928
bool IntResourceProperty::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357e18
bool IntResourceProperty::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32f1c8
String IntResourceProperty::GetDescription()
{
    return String(GetCD()->m_sName);
}

// 0x2b8eb0: the value points at an int
void IntResourceProperty::SetValue(void *value)
{
    m_iValue = *(int *)value;
}

// 0x2b8ebc: a pointer to the int
void *IntResourceProperty::GetValue()
{
    return &m_iValue;
}

// ---------------------------------------------------------------- StringResourceProperty

// 0x35f690
StringResourceProperty::StringResourceProperty()
{
}

// 0x35f81c
StringResourceProperty::~StringResourceProperty()
{
}

// 0x35f78c
void *StringResourceProperty::InstantiateClass()
{
    return new StringResourceProperty();
}

// 0x2b8e84
ClassDesc *StringResourceProperty::GetCD()
{
    return CD;
}

// 0x3608ec
bool StringResourceProperty::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357dd0
bool StringResourceProperty::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32f194
String StringResourceProperty::GetDescription()
{
    return String(GetCD()->m_sName);
}

// 0x3330b0: the value points at text
void StringResourceProperty::SetValue(void *value)
{
    m_sValue = (const char *)value;
}

// 0x2b8ec4: a pointer to the String
void *StringResourceProperty::GetValue()
{
    return &m_sValue;
}

// ---------------------------------------------------------------- QualityInfo

// 0x35d814: the quality is left unset by the game until SetQuality
QualityInfo::QualityInfo()
{
    m_nQuality = 0;
}

// 0x42d1d4
QualityInfo::QualityInfo(const QualityInfo &other) : nwObject(other), m_Properties(other.m_Properties)
{
    m_nQuality = other.m_nQuality;
}

// 0x42d17c
QualityInfo &QualityInfo::operator=(const QualityInfo &other)
{
    m_Flags = other.m_Flags;
    m_iOwnerProcess = other.m_iOwnerProcess;
    m_nQuality = other.m_nQuality;
    m_Properties.m_Items = other.m_Properties.m_Items;
    m_Properties.m_nCount = other.m_Properties.m_nCount;
    return *this;
}

// 0x3da924: deletes its properties
QualityInfo::~QualityInfo()
{
    for (int i = 0; i < m_Properties.m_nCount; i++) {
        if (m_Properties[i] != nullptr)
            delete m_Properties[i];
    }
}

// 0x35d860
void *QualityInfo::InstantiateClass()
{
    return new QualityInfo();
}

// 0x2b8e54
ClassDesc *QualityInfo::GetCD()
{
    return CD;
}

// 0x3609a0
bool QualityInfo::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357ea8
bool QualityInfo::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32f1fc
String QualityInfo::GetDescription()
{
    return String(GetCD()->m_sName);
}

// 0x30e9d8
int QualityInfo::GetQuality()
{
    return m_nQuality;
}

// 0x30ea64
void QualityInfo::SetQuality(int quality)
{
    m_nQuality = quality;
}

// 0x3da944: new slots are empty
void QualityInfo::SetPropertiesCount(int count)
{
    if ((unsigned long long)m_Properties.m_Items.size() < (unsigned long long)(unsigned int)count)
        m_Properties.m_Items.resize((size_t)(unsigned int)count, nullptr);
    m_Properties.m_nCount = count;
}

// 0x35f6e0: type 5 is a string, anything else an int
void QualityInfo::SetPropertyType(int index, int type)
{
    ResourceProperty *property;
    if (type == 5)
        property = new StringResourceProperty();
    else
        property = new IntResourceProperty();
    m_Properties[index] = property;
    m_Properties[index]->SetPropertyType(type);
}

// 0x30ea80: the value is handed over as a pointer to the int, also to a string property, which then takes the int's
// bytes as its text. The int is followed by a 0 here, so that text always ends.
void QualityInfo::SetPropertyValue(int index, int value)
{
    struct { int value; char end; } argument = { value, 0 };
    m_Properties[index]->SetValue(&argument.value);
}

// 0x30e960: the value of the first property of this type, null when there is none
void *QualityInfo::GetResourceProperty(int type)
{
    for (int i = 0; i < m_Properties.m_nCount; i++) {
        if (m_Properties[i]->GetPropertyType() == type)
            return m_Properties[i]->GetValue();
    }
    return nullptr;
}

// ---------------------------------------------------------------- ResourceInfo

// 0x35f578: the type is left unset by the game until SetResourceType
ResourceInfo::ResourceInfo()
{
    m_eResourceType = 0;
    m_pBuffer = nullptr;
}

// 0x43352c: the qualities are copied with the properties they share
ResourceInfo::ResourceInfo(const ResourceInfo &other) : nwObject(other), m_sResourceFileName(other.m_sResourceFileName), m_Qualities(other.m_Qualities)
{
    m_eResourceType = other.m_eResourceType;
    m_pBuffer = nullptr;
}

// 0x4334c4
ResourceInfo &ResourceInfo::operator=(const ResourceInfo &other)
{
    m_Flags = other.m_Flags;
    m_iOwnerProcess = other.m_iOwnerProcess;
    m_sResourceFileName = other.m_sResourceFileName;
    m_eResourceType = other.m_eResourceType;
    m_Qualities.m_Items = other.m_Qualities.m_Items;
    m_Qualities.m_nCount = other.m_Qualities.m_nCount;
    return *this;
}

// 0x42d868
ResourceInfo::~ResourceInfo()
{
    if (m_pBuffer != nullptr)
        delete[] m_pBuffer;
    m_pBuffer = nullptr;
    m_Qualities.m_Items.resize(0, QualityInfo());
    m_Qualities.m_nCount = 0;
}

// 0x35f5e4
void *ResourceInfo::InstantiateClass()
{
    return new ResourceInfo();
}

// 0x2b8e44
ClassDesc *ResourceInfo::GetCD()
{
    return CD;
}

// 0x3609dc
bool ResourceInfo::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357ef0
bool ResourceInfo::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32f7c4: the class name
String ResourceInfo::GetDescription()
{
    return String(CD->m_sName);
}

// 0x337930: the folder and name, separated by '/'
void ResourceInfo::SetResourceName(char *name)
{
    m_sResourceFileName = Paths::ConcatNameWithPath(Paths::GetLocation(name), Paths::GetFilename(String(name)));
}

// 0x30e958
const String &ResourceInfo::GetResourceFileName() const
{
    return m_sResourceFileName;
}

// 0x30e950
void ResourceInfo::SetResourceType(int type)
{
    m_eResourceType = type;
}

// 0x42d888
void ResourceInfo::SetQualitiesCount(int count)
{
    if ((unsigned long long)m_Qualities.m_Items.size() < (unsigned long long)(unsigned int)count)
        m_Qualities.m_Items.resize((size_t)(unsigned int)count, QualityInfo());
    m_Qualities.m_nCount = count;
}

// 0x30ea6c
void ResourceInfo::SetQuality(int index, int quality)
{
    m_Qualities[index].SetQuality(quality);
}

// 0x3da994
void ResourceInfo::SetPropertiesCount(int index, int count)
{
    m_Qualities[index].SetPropertiesCount(count);
}

// 0x35f774
void ResourceInfo::SetPropertyType(int index, int property, int type)
{
    m_Qualities[index].SetPropertyType(property, type);
}

// 0x30eab4
void ResourceInfo::SetPropertyValue(int index, int property, int value)
{
    m_Qualities[index].SetPropertyValue(property, value);
}

// 0x30e9e0: the value of a property type in the quality with this number, null when there is none
void *ResourceInfo::GetPropertyValue(int quality, int type)
{
    for (int i = 0; i < m_Qualities.m_nCount; i++) {
        if (m_Qualities[i].GetQuality() == quality)
            return m_Qualities[i].GetResourceProperty(type);
    }
    return nullptr;
}

} } }
