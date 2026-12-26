// NamcoWorks::System::Resources: the resource information read from the .apk's header.bin, one ResourceInfo per
// resource file with its qualities and their properties
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorksApi/Types/Array.h"

namespace NamcoWorks { namespace System { namespace Resources {

// A typed value; the type is the number header.bin gives (5 makes a string, anything else an int)
class ResourceProperty : public Reflection::nwObject
{
public:
    int m_ePropertyType;    // 0x0c

    static Reflection::ClassDesc *CD;

    ResourceProperty();
    ~ResourceProperty() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    virtual void SetPropertyType(int type);
    virtual int GetPropertyType();
    virtual void SetValue(void *value);
    virtual void *GetValue();
};

class IntResourceProperty : public ResourceProperty
{
public:
    int m_iValue;           // 0x18

    static Reflection::ClassDesc *CD;

    IntResourceProperty();
    ~IntResourceProperty() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    void SetValue(void *value) override;
    void *GetValue() override;
};

class StringResourceProperty : public ResourceProperty
{
public:
    NamcoWorksApi::Types::String m_sValue;  // 0x18

    static Reflection::ClassDesc *CD;

    StringResourceProperty();
    ~StringResourceProperty() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    void SetValue(void *value) override;
    void *GetValue() override;
};

// The properties of one quality of a resource (0x40 bytes). Copies share the properties, as in the game.
class QualityInfo : public Reflection::nwObject
{
public:
    int m_nQuality;                                             // 0x0c
    NamcoWorksApi::Types::Array<ResourceProperty *> m_Properties;  // 0x10

    static Reflection::ClassDesc *CD;

    QualityInfo();
    QualityInfo(const QualityInfo &other);
    QualityInfo &operator=(const QualityInfo &other);
    ~QualityInfo() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;

    int GetQuality();
    void SetQuality(int quality);
    void SetPropertiesCount(int count);
    void SetPropertyType(int index, int type);
    void SetPropertyValue(int index, int value);
    void *GetResourceProperty(int type);
};

// One resource file (0x78 bytes)
class ResourceInfo : public Reflection::nwObject
{
public:
    NamcoWorksApi::Types::String m_sResourceFileName;       // 0x10: "folder/name", with '/'
    int m_eResourceType;                                    // 0x40
    NamcoWorksApi::Types::Array<QualityInfo> m_Qualities;   // 0x48
    unsigned char *m_pBuffer;                               // 0x70: never set; freed with the info

    static Reflection::ClassDesc *CD;

    ResourceInfo();
    ResourceInfo(const ResourceInfo &other);
    ResourceInfo &operator=(const ResourceInfo &other);
    ~ResourceInfo() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;

    void SetResourceName(char *name);
    const NamcoWorksApi::Types::String &GetResourceFileName() const;
    void SetResourceType(int type);
    void SetQualitiesCount(int count);
    void SetQuality(int index, int quality);
    void SetPropertiesCount(int index, int count);
    void SetPropertyType(int index, int property, int type);
    void SetPropertyValue(int index, int property, int value);
    void *GetPropertyValue(int quality, int type);
};

} } }
