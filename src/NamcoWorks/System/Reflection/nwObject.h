// NamcoWorks::System::Reflection::nwObject, nw_property and the string/category properties (libfmk.so, arm64).
// A reflected object holds its properties as members. Each class records, per property, the member's byte offset
// in the object (ClassPropertyDesc::m_nOffset); GetProperty(i) finds the property at object + offset.
// A category is not a member: its desc holds an index into ClassDesc::m_PropertyObjects instead.
#pragma once
#include "NamcoWorksApi/Types/Color.h"
#include "NamcoWorksApi/Types/StringUTF8.h"
#include "NamcoWorksApi/Math/Vector2.h"
#include "NamcoWorksApi/Math/Vector3.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

namespace NamcoWorksApi { namespace Streams { class Stream; } }

namespace NamcoWorks { namespace System { namespace Reflection {

class nwObject
{
public:
    enum {
        FLAG_VALUES_UPDATED = 0x01,     // set by InvalidateProperties, read and cleared by ValuesUpdated
        FLAG_INVALIDATED = 0x02,        // a property of the object was invalidated
        FLAG_DESERIALIZING = 0x04,      // property invalidations wait for the kernel's next frame
        FLAG_DESERIALIZED = 0x08
    };

    unsigned char m_Flags;          // 0x08
    unsigned char m_iOwnerProcess;  // 0x09: the kernel process that was running when the object was made

    static ClassDesc *CD;

    nwObject();
    virtual ClassDesc *GetCD();
    virtual bool IsKindOf(char *name);
    virtual bool IsKindOf(ClassDesc *desc);
    virtual ~nwObject();
    virtual NamcoWorksApi::Types::String GetDescription() = 0;
    virtual void DefaultConstruction();
    virtual void OnPropertyChanged(nw_property *property);
    virtual nwObject *Clone();
    virtual nwObject *CloneSafe();
    virtual nwObject *DynamicCast(ClassDesc *desc);
    virtual bool OnSerializingProperty(NamcoWorksApi::Streams::Stream *stream, nw_property *property);
    virtual bool OnDeserializingProperty(NamcoWorksApi::Streams::Stream *stream, nw_property *property);
    virtual void OnDeserialized();
    virtual void DoAddProperties();
    virtual unsigned char GetOwnerProcess();

    void AddProperty(const char *displayName, const char *name, nw_property *property);
    void AddCategory(const char *name);
    int GetPropertiesCount();
    int GetPropertiesCountWithoutCategories();
    nw_property *GetProperty(const int &index);
    int GetPropertyIndex(nw_property *property);
    ClassPropertyDesc *GetPropertyDesc(nw_property *property);
    long long GetPropertyLocationOffset(nw_property *property);
    bool PropertyLocationExist(nw_property *property);
    nw_property *FindProperty(const char *name);
    void GetCategories(NamcoWorksApi::Types::Array<nw_property *> &categories);
    void CopyPropertiesFrom(nwObject *other, const char *category);
    bool Equals(nwObject *other);
    void InvalidateProperties();
    bool ValuesUpdated();
    static void Serialize(nwObject *object, NamcoWorksApi::Streams::Stream *stream);
    static bool Deserialize(NamcoWorksApi::Streams::Stream *stream, nwObject *object);
    static nwObject *Deserialize(NamcoWorksApi::Streams::Stream *stream);
};

class nw_property
{
public:
    enum {
        FLAG_READ_ONLY = 0x001,
        FLAG_HIDDEN = 0x002,
        FLAG_NUMBER = 0x008,            // set by nw_property_int; nothing ported so far reads it
        FLAG_DISABLED = 0x080,
        FLAG_TYPED = 0x100,             // Serialize writes the class and display names with the value
        FLAG_DELAYED = 0x200            // invalidated in the kernel's next frame while its owner is being read
    };

    nwObject *m_pOwner;             // 0x08
    unsigned short m_Flags;         // 0x10

    static ClassDesc *CD;

    nw_property();
    nw_property(const nw_property &other);
    static void *InstantiateClass();
    virtual ClassDesc *GetCD();
    virtual bool IsKindOf(char *name);
    virtual bool IsKindOf(ClassDesc *desc);
    virtual ~nw_property();
    virtual NamcoWorksApi::Types::String ToString() const;
    virtual void FromString(const char *text);
    virtual void ToBufferData(void **data, long long &size);
    virtual void FromBufferData(void *data, const long long &size);
    virtual void Invalidate();
    virtual NamcoWorksApi::Types::String &GetName();
    virtual NamcoWorksApi::Types::String &GetDisplayName();
    virtual bool Equals(nw_property *other);
    virtual NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> *GetTemporaryExtraStringValues();
    virtual void DeleteTemporaryExtraStringValues();
    virtual void SetTemporaryExtraStringValues(NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> *values);

    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> &GetExtraStringValues();
    void SetOwner(void *owner);
    nwObject *GetOwner();
    void SetEnabled(bool enabled);
    void SetReadOnly(bool readOnly);
    void SetVisible(bool visible);
};

class nw_property_string : public nw_property
{
public:
    NamcoWorksApi::Types::String m_sValue;  // 0x18

    static ClassDesc *CD;

    nw_property_string();
    nw_property_string(const nw_property_string &other);
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_string() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    operator NamcoWorksApi::Types::String &();
    const char *c_str();
    nw_property_string &operator=(const char *text);
    nw_property_string &operator=(const NamcoWorksApi::Types::String &text);
    nw_property_string &operator=(const nw_property_string &other);
};

// A UTF-8 text, kept packed like any StringUTF8
class nw_property_stringUTF8 : public nw_property
{
public:
    NamcoWorksApi::Types::StringUTF8 m_sValue;  // 0x18

    static ClassDesc *CD;

    nw_property_stringUTF8();
    nw_property_stringUTF8(const nw_property_stringUTF8 &other);
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_stringUTF8() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    operator NamcoWorksApi::Types::StringUTF8 &();
    const char *c_str() const;
    nw_property_stringUTF8 &operator=(const char *text);
    nw_property_stringUTF8 &operator=(const NamcoWorksApi::Types::StringUTF8 &text);
    nw_property_stringUTF8 &operator=(const NamcoWorksApi::Types::String &text);
    nw_property_stringUTF8 &operator=(const nw_property_stringUTF8 &other);
};

// A heading that groups the properties after it; its name is its value
class nw_property_category : public nw_property_string
{
public:
    static ClassDesc *CD;

    nw_property_category();
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_category() override;
    NamcoWorksApi::Types::String &GetName() override;
    NamcoWorksApi::Types::String &GetDisplayName() override;
    nw_property_category &operator=(const char *text);
    nw_property_category &operator=(const NamcoWorksApi::Types::String &text);
};

class nw_property_int : public nw_property
{
public:
    int m_iValue;   // 0x14

    static ClassDesc *CD;

    nw_property_int();
    nw_property_int(const int &value);
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_int() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    operator int();
    nw_property_int &operator=(int value);
    nw_property_int &operator=(const nw_property_int &other);
};

// A string naming a resource file
class nw_property_resource : public nw_property_string
{
public:
    static ClassDesc *CD;

    nw_property_resource();
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_resource() override;
    void FromString(const char *text) override;

    nw_property_resource &operator=(char *text);
    nw_property_resource &operator=(NamcoWorksApi::Types::String text);
    nw_property_resource &operator=(const nw_property_resource &other);
};

// One of a list of named values. The names come first in the list of extra values, then the values as text. The first
// object of a class has its own list until AddProperty records it in the class; later objects use the class's list.
class nw_property_enum : public nw_property
{
public:
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> *m_pItems;  // 0x18
    bool m_bOwnsItems;      // 0x20
    int m_iValue;           // 0x24: the value, not its position

    static ClassDesc *CD;

    nw_property_enum();
    nw_property_enum(const int &value);
    nw_property_enum(const char *names, const int *values);
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_enum() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> *GetTemporaryExtraStringValues() override;
    void DeleteTemporaryExtraStringValues() override;
    void SetTemporaryExtraStringValues(NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> *values) override;

    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> *GetItemNamesAndValues();
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> GetItemNames();
    NamcoWorksApi::Types::Array<int> GetItemValues();
    void SetItemNames(const char *names);
    void AddItemValue(const int &value);
    void SetItemValues(const int *values);
    void SetItemValues(const int &v1);
    void SetItemValues(const int &v1, const int &v2);
    void SetItemValues(const int &v1, const int &v2, const int &v3);
    void SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4);
    void SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4, const int &v5);
    void SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4, const int &v5, const int &v6);
    void SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4, const int &v5, const int &v6, const int &v7);
    void SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4, const int &v5, const int &v6, const int &v7, const int &v8);
    void SetYesNo();
    void SetEnabledDisabled();
    int FindValue(const int &value);
    int FindValueByName(const char *name);

    operator int();
    nw_property_enum &operator=(int value);
    nw_property_enum &operator=(const nw_property_enum &other);
};

// Yes (1) or No (0)
class nw_property_bool : public nw_property_enum
{
public:
    static ClassDesc *CD;

    nw_property_bool();
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_bool() override;

    operator bool();
    nw_property_bool &operator=(bool value);
};

class nw_property_float : public nw_property
{
public:
    float m_fValue;     // 0x14

    static ClassDesc *CD;

    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_float() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    nw_property_float();
    nw_property_float(const float &value);
    operator float();
    nw_property_float &operator=(float value);
    nw_property_float &operator=(const nw_property_float &other);
};

class nw_property_int_hexa : public nw_property
{
public:
    int m_iValue;       // 0x14

    static ClassDesc *CD;

    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_int_hexa() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    nw_property_int_hexa();
    nw_property_int_hexa(const int &value);
    operator int();
    nw_property_int_hexa &operator=(int value);
    nw_property_int_hexa &operator=(const nw_property_int_hexa &other);
};

class nw_property_check : public nw_property
{
public:
    bool m_bValue;      // 0x12: "T" or "F"; setting it does not invalidate

    static ClassDesc *CD;

    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_check() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    nw_property_check();
    nw_property_check(const nw_property_check &other);
    operator bool();
    void Toggle();
    void operator=(bool value);
    void operator=(const nw_property_check &other);
};

class nw_property_color : public nw_property
{
public:
    NamcoWorksApi::Types::Color m_Value;   // 0x12: "r, g, b, a"

    static ClassDesc *CD;

    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_color() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    nw_property_color();
    nw_property_color(const NamcoWorksApi::Types::Color &value);
    operator const NamcoWorksApi::Types::Color();
    nw_property_color &operator=(NamcoWorksApi::Types::Color value);
    nw_property_color &operator=(const nw_property_color &other);
};

class nw_property_list : public nw_property
{
public:
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> m_Values;   // 0x18
    int m_iIndex;       // 0x48: the chosen value's position, -1 for a name not in the list

    static ClassDesc *CD;

    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_list() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    nw_property_list();
    nw_property_list(const nw_property_list *other);
    nw_property_list(const char *values);
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> *GetValues();
    void SetValues(const char *values);
    int FindValue(const char *value);
    int FindValue(NamcoWorksApi::Types::String value);
    operator NamcoWorksApi::Types::String();
    nw_property_list &operator=(const char *value);
    nw_property_list &operator=(char *value);
    nw_property_list &operator=(NamcoWorksApi::Types::String value);
};

class nw_property_object : public nw_property
{
public:
    nwObject *m_pObject;        // 0x18
    ClassDesc *m_pObjectClass;  // 0x20
    bool m_bOwnsObject;         // 0x28: never set by the library

    static ClassDesc *CD;

    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_object() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;
    void ToBufferData(void **data, long long &size) override;
    void FromBufferData(void *data, const long long &size) override;

    nw_property_object();
    nw_property_object(nwObject *object);
    NamcoWorksApi::Types::String GetDescription();
    nw_property_object &operator=(nwObject *object);
    nw_property_object &operator=(const nw_property_object &other);
};

class nw_property_int_array : public nw_property
{
public:
    NamcoWorksApi::Types::Array<int> m_Values;   // 0x18

    static ClassDesc *CD;

    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_int_array() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;
    void ToBufferData(void **data, long long &size) override;
    void FromBufferData(void *data, const long long &size) override;

    nw_property_int_array();
};

class nw_property_string_array : public nw_property
{
public:
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> m_Values;   // 0x18

    static ClassDesc *CD;

    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_string_array() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;
    void ToBufferData(void **data, long long &size) override;
    void FromBufferData(void *data, const long long &size) override;

    nw_property_string_array();
};

class nw_property_string_list : public nw_property_string
{
public:

    static ClassDesc *CD;

    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_string_list() override;

    nw_property_string_list();
    void AddItem(const char *item);
    void RemoveItem(const char *item);
    void GetItems(NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> &items);
};

class nw_property_vector2 : public nw_property
{
public:
    NamcoWorksApi::Math::Vector2 m_Value;  // 0x14: "x, y"

    static ClassDesc *CD;

    nw_property_vector2();
    nw_property_vector2(const NamcoWorksApi::Math::Vector2 &value);
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_vector2() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    operator NamcoWorksApi::Math::Vector2();
    nw_property_vector2 &operator=(NamcoWorksApi::Math::Vector2 value);
    nw_property_vector2 &operator=(const nw_property_vector2 &other);
};

class nw_property_vector3 : public nw_property
{
public:
    NamcoWorksApi::Math::Vector3 m_Value;  // 0x14: "x, y, z"

    static ClassDesc *CD;

    nw_property_vector3();
    nw_property_vector3(const NamcoWorksApi::Math::Vector3 &value);
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_vector3() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;

    operator NamcoWorksApi::Math::Vector3();
    nw_property_vector3 &operator=(NamcoWorksApi::Math::Vector3 value);
    nw_property_vector3 &operator=(const nw_property_vector3 &other);
};

class nw_property_vector3_array : public nw_property
{
public:
    NamcoWorksApi::Types::Array<NamcoWorksApi::Math::Vector3> m_Values;   // 0x18

    static ClassDesc *CD;

    nw_property_vector3_array();
    static void *InstantiateClass();
    ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(ClassDesc *desc) override;
    ~nw_property_vector3_array() override;
    NamcoWorksApi::Types::String ToString() const override;
    void FromString(const char *text) override;
    void ToBufferData(void **data, long long &size) override;
    void FromBufferData(void *data, const long long &size) override;
};

} } }
