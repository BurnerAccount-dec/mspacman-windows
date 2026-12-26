// NamcoWorks::System::Reflection::nwObject, nw_property, nw_property_string, nw_property_category, and the parts of
// ClassDesc/ClassLibrary that need them, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Events/EventDispatcher.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "NamcoWorksApi/Split.h"
#include "Platform/Log.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace NamcoWorks { namespace System { namespace Reflection {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Streams::Stream;
using NamcoWorksApi::Streams::MemStream;

ClassDesc *nwObject::CD;
ClassDesc *nw_property::CD;
ClassDesc *nw_property_string::CD;
ClassDesc *nw_property_stringUTF8::CD;
ClassDesc *nw_property_category::CD;

// ---------------------------------------------------------------- ClassDesc / ClassLibrary

// 0x383a5c: the category properties the class made are deleted with it
ClassDesc::~ClassDesc()
{
    for (long i = 0; (int)i < m_PropertyObjects.m_nCount; i++) {
        nw_property *property = m_PropertyObjects[(int)i];
        if (property != nullptr)
            delete property;
    }
    for (long i = 0; (int)i < m_Properties.m_nCount; i++) {
        ClassPropertyDesc *desc = m_Properties[(int)i];
        if (desc != nullptr)
            delete desc;
    }
}

// 0x383bb0: deletes the tracked instances (none: AddInstance does nothing), then every class
void ClassLibrary::Cleanup()
{
    while (m_Instances.m_nCount != 0) {
        if (m_Instances[0] != nullptr)
            delete m_Instances[0];
    }
    m_Instances.Clear();
    for (long i = 0; (int)i < m_Classes.m_nCount; i++) {
        ClassDesc *desc = m_Classes[(int)i];
        if (desc != nullptr)
            delete desc;
    }
    m_Classes.Clear();
}

// 0x383c34
ClassLibrary::~ClassLibrary()
{
    Cleanup();
}

// 0x365c10
void ClassLibrary::GetClassInstaces(ClassDesc *kind, Array<void *> &found)
{
    found.m_nCount = 0;
    for (long i = 0; (int)i < m_Instances.m_nCount; i++) {
        nwObject *object = m_Instances[(int)i];
        if (object->IsKindOf(kind)) {
            void *pointer = m_Instances[(int)i];
            found.Add(pointer);
        }
    }
}

// ---------------------------------------------------------------- nwObject

// 0x35a3c8
nwObject::nwObject()
{
    ClassLibrary::AddInstance(ClassLibrary::Instance());
    m_Flags = 0;
    m_iOwnerProcess = (unsigned char)Kernel::Root::GetCurrentTimesliceProcess();
}

// 0x35dd74: events the object sent are marked as from a deleted sender
nwObject::~nwObject()
{
    ClassLibrary::RemoveInstance(ClassLibrary::Instance());
    if (Kernel::Root::Events() != nullptr)
        Kernel::Root::Events()->RemoveFromSender(this);
}

// 0x2b1e40
ClassDesc *nwObject::GetCD()
{
    return CD;
}

// 0x3616cc
bool nwObject::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359600
bool nwObject::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b8220
void nwObject::DefaultConstruction()
{
}

// 0x2b1e50
void nwObject::OnPropertyChanged(nw_property *)
{
}

// 0x35f8fc: a new object of the same class with the properties copied over
nwObject *nwObject::Clone()
{
    nwObject *copy = (nwObject *)ClassLibrary::Instance()->InvokeConstructor(GetCD());
    copy->CopyPropertiesFrom(this, nullptr);
    return copy;
}

// 0x35fd34: a copy made by writing the object to memory and reading it back
nwObject *nwObject::CloneSafe()
{
    MemStream memory;
    memory.Open(Stream::OPEN_READWRITE);
    Serialize(this, &memory);
    memory.Seek(Stream::SEEK_POS_BEGIN, 0);
    nwObject *copy = Deserialize(&memory);
    memory.Close();
    return copy;
}

// 0x2b81cc: the object itself when it is of that kind and its class has exactly one base class, else null
nwObject *nwObject::DynamicCast(ClassDesc *desc)
{
    if (!IsKindOf(desc) || GetCD()->m_BaseIDs.m_nCount != 1)
        return nullptr;
    return this;
}

// 0x2b81bc
bool nwObject::OnSerializingProperty(Stream *, nw_property *)
{
    return false;
}

// 0x2b81c4
bool nwObject::OnDeserializingProperty(Stream *, nw_property *)
{
    return false;
}

// 0x2b1e54
void nwObject::OnDeserialized()
{
}

// 0x2b81b8
void nwObject::DoAddProperties()
{
}

// 0x2b8224
unsigned char nwObject::GetOwnerProcess()
{
    return m_iOwnerProcess;
}

// 0x384e68: the first object of a class to add a property records it in the class. While a category is open
// (m_nPropertiesOffset >= 0) the property goes right after the category's other properties.
// For a property already recorded, its extra values are handed back to it from the class.
void nwObject::AddProperty(const char *displayName, const char *name, nw_property *property)
{
    property->SetOwner(this);
    ClassDesc *desc = GetCD();
    if (!PropertyLocationExist(property)) {
        ClassPropertyDesc *propertyDesc = new ClassPropertyDesc();
        propertyDesc->m_sName = name;
        propertyDesc->m_sDisplayName = displayName;
        propertyDesc->m_nOffset = GetPropertyLocationOffset(property);
        if (property->GetTemporaryExtraStringValues() != nullptr) {
            Array<String> *values = property->GetTemporaryExtraStringValues();
            propertyDesc->m_Values.m_Items = values->m_Items;
            propertyDesc->m_Values.m_nCount = values->m_nCount;
        }
        int insertAt = desc->m_nPropertiesOffset;
        if (insertAt < 0) {
            desc->m_Properties.Add(propertyDesc);
        } else {
            int count = desc->m_Properties.m_nCount;
            if (count < insertAt) {
                unsigned int size = (unsigned int)(insertAt + 1);
                if ((unsigned long long)desc->m_Properties.m_Items.size() < (unsigned long long)size)
                    desc->m_Properties.m_Items.resize((size_t)size, nullptr);
                desc->m_Properties.m_nCount = (int)size;
                desc->m_Properties[desc->m_nPropertiesOffset] = propertyDesc;
            } else {
                int size = count + 1;
                if ((unsigned long long)desc->m_Properties.m_Items.size() < (unsigned long long)(long long)size)
                    desc->m_Properties.m_Items.resize((size_t)size, nullptr);
                desc->m_Properties.m_nCount = size;
                ClassPropertyDesc **items = desc->m_Properties.m_Items.data();
                int i = count;
                while (desc->m_nPropertiesOffset < i) {
                    items[i] = items[i - 1];
                    i--;
                }
                items[desc->m_nPropertiesOffset] = propertyDesc;
            }
            desc->m_nPropertiesOffset = desc->m_nPropertiesOffset + 1;
        }
    } else {
        property->DeleteTemporaryExtraStringValues();
        ClassPropertyDesc *propertyDesc = GetPropertyDesc(property);
        property->SetTemporaryExtraStringValues(&propertyDesc->m_Values);
        desc->m_bPropertiesAdded = true;
    }
}

// 0x3892f8: opens a category (made once per class); properties added after it go under it
void nwObject::AddCategory(const char *name)
{
    ClassDesc *desc = GetCD();
    int at;
    for (at = 0; at < desc->m_Properties.m_nCount; at++) {
        ClassPropertyDesc *propertyDesc = desc->m_Properties[at];
        if (propertyDesc->m_bCategory && propertyDesc->m_sDisplayName.Equals(name))
            break;
    }
    if (at >= desc->m_Properties.m_nCount) {
        nw_property_category *category = new nw_property_category();
        category->m_sValue = name;
        category->SetOwner(nullptr);
        nw_property *added = category;
        desc->m_PropertyObjects.Add(added);
        ClassPropertyDesc *propertyDesc = new ClassPropertyDesc();
        propertyDesc->m_sName = name;
        propertyDesc->m_sDisplayName = name;
        propertyDesc->m_bCategory = true;
        propertyDesc->m_nOffset = (long long)(desc->m_PropertyObjects.m_nCount - 1);
        desc->m_Properties.Add(propertyDesc);
        at = desc->m_Properties.m_nCount - 1;
    }
    GetCD()->m_nPropertiesOffset = at + 1;
}

// 0x2eefb8
int nwObject::GetPropertiesCount()
{
    return GetCD()->m_Properties.m_nCount;
}

// 0x2ef488
int nwObject::GetPropertiesCountWithoutCategories()
{
    int count = 0;
    for (int i = 0; i < GetPropertiesCount(); i++) {
        if (!GetProperty(i)->IsKindOf(nw_property_category::CD))
            count++;
    }
    return count;
}

// 0x2eefdc: a member at its offset in the object, or for a category the class's own category object
nw_property *nwObject::GetProperty(const int &index)
{
    ClassPropertyDesc *propertyDesc = GetCD()->m_Properties[index];
    if (!propertyDesc->m_bCategory)
        return (nw_property *)((char *)this + GetCD()->m_Properties[index]->m_nOffset);
    return GetCD()->m_PropertyObjects[(int)GetCD()->m_Properties[index]->m_nOffset];
}

// 0x2ef308
int nwObject::GetPropertyIndex(nw_property *property)
{
    int i = 0;
    while (true) {
        if (GetPropertiesCount() <= i)
            return -1;
        if (property == GetProperty(i))
            break;
        i++;
    }
    return i;
}

// 0x2ef380: for a property that is not this object's, the index is -1 and the read is out of range, as in the game
ClassPropertyDesc *nwObject::GetPropertyDesc(nw_property *property)
{
    int index = GetPropertyIndex(property);
    return GetCD()->m_Properties.m_Items.data()[index];
}

// 0x2ef404
long long nwObject::GetPropertyLocationOffset(nw_property *property)
{
    return (long long)((char *)property - (char *)this);
}

// 0x2ef40c: compares against every desc's offset, categories' indices included
bool nwObject::PropertyLocationExist(nw_property *property)
{
    long long offset = GetPropertyLocationOffset(property);
    ClassDesc *desc = GetCD();
    for (long i = 0; (int)i < desc->m_Properties.m_nCount; i++) {
        if (desc->m_Properties[(int)i]->m_nOffset == offset)
            return true;
    }
    return false;
}

// 0x3178ac: by member name; categories are skipped
nw_property *nwObject::FindProperty(const char *name)
{
    int i = 0;
    while (true) {
        if (GetPropertiesCount() <= i)
            return nullptr;
        if (GetProperty(i)->GetName().Equals(name) && !GetProperty(i)->IsKindOf(nw_property_category::CD))
            return GetProperty(i);
        i++;
    }
}

// 0x339cfc
void nwObject::GetCategories(Array<nw_property *> &categories)
{
    categories.m_nCount = 0;
    for (int i = 0; i < GetPropertiesCount(); i++) {
        nw_property *property = GetProperty(i);
        if (property->IsKindOf(nw_property_category::CD))
            categories.Add(property);
    }
}

// 0x317d74: copies every property, or with a category only the ones under it, by the properties' buffer data.
// Two properties at the same index with different names stop the game (a breakpoint trap) when the other object
// has properties.
void nwObject::CopyPropertiesFrom(nwObject *other, const char *category)
{
    GetCD();
    other->GetCD();
    bool copying = category == nullptr;
    for (int i = 0; i < GetPropertiesCount(); i++) {
        nw_property *mine = GetProperty(i);
        nw_property *theirs = other->GetProperty(i);
        if (category != nullptr) {
            bool isCategory = theirs->IsKindOf(nw_property_category::CD);
            if (isCategory && !copying) {
                copying = theirs->GetDisplayName().Equals(category);
                continue;
            }
            if (theirs->IsKindOf(nw_property_category::CD)) {
                copying = false;
                continue;
            }
        }
        if (!copying) {
            copying = false;
        } else if (!theirs->GetName().Equals(mine->GetName())) {
            if (0 < other->GetPropertiesCount())
                abort();
        } else {
            void *data;
            long long size;
            theirs->ToBufferData(&data, size);
            if (size != 0) {
                mine->FromBufferData(data, size);
                delete[] (char *)data;
            }
        }
    }
    if ((other->m_Flags >> 3 & 1) == 0)
        m_Flags = (unsigned char)(m_Flags & 0xf7);
    else
        m_Flags = (unsigned char)(m_Flags | FLAG_DESERIALIZED);
}

// 0x2ef514: same class and every non-category property equal
bool nwObject::Equals(nwObject *other)
{
    long long id = GetCD()->m_nID;
    if (id != other->GetCD()->m_nID)
        return false;
    for (int i = 0; i < GetPropertiesCount(); i++) {
        nw_property *property = GetProperty(i);
        if (!property->IsKindOf(nw_property_category::CD)) {
            if (!property->Equals(other->GetProperty(i)))
                return false;
        }
    }
    return true;
}

// 0x2ef478
void nwObject::InvalidateProperties()
{
    m_Flags = (unsigned char)(m_Flags | FLAG_VALUES_UPDATED);
}

// 0x2eefa4: reads and clears FLAG_VALUES_UPDATED
bool nwObject::ValuesUpdated()
{
    unsigned char flags = m_Flags;
    m_Flags = (unsigned char)(flags & 0xfe);
    return (flags & 1) != 0;
}

// 0x2ef750: class name, property count, then per property (categories left out): name, typed flag, [property class,
// display name, the name of the category it is under or a 0 byte], value size and value.
// The owner may write a property itself.
void nwObject::Serialize(nwObject *object, Stream *stream)
{
    stream->WriteString(object->GetCD()->m_sName.c_str());
    stream->WriteInt32(object->GetPropertiesCountWithoutCategories());
    int i = 0;
    nw_property *lastCategory = nullptr;
    while (true) {
        if (object->GetPropertiesCount() <= i)
            return;
        nw_property *property = object->GetProperty(i);
        nw_property *nextCategory = property;
        if (!property->IsKindOf(nw_property_category::CD)) {
            stream->WriteString(property->GetName().c_str());
            stream->WriteInt8((signed char)((unsigned char)(property->m_Flags >> 8) & 1));
            if ((property->m_Flags >> 8 & 1) != 0) {
                stream->WriteString(property->GetCD()->m_sName.c_str());
                stream->WriteString(property->GetDisplayName().c_str());
                if (lastCategory == nullptr)
                    stream->WriteInt8(0);
                else
                    stream->WriteString(lastCategory->GetDisplayName().c_str());
            }
            nextCategory = lastCategory;
            if (property->GetOwner() == nullptr || !property->GetOwner()->OnSerializingProperty(stream, property)) {
                void *data;
                long long size;
                property->ToBufferData(&data, size);
                stream->WriteInt32((int)size);
                stream->WriteBuffer(data, (int)size);
                if (size != 0)
                    delete[] (char *)data;
            }
        }
        i++;
        lastCategory = nextCategory;
    }
}

// 0x32b4cc: reads what Serialize wrote into the object; properties the object lacks are skipped.
// Invalidations wait for the next kernel frame while it reads.
bool nwObject::Deserialize(Stream *stream, nwObject *object)
{
    if (object == nullptr)
        return false;
    char text[0x200];
    stream->ReadString(text);
    if (!object->GetCD()->m_sName.Equals(text)) {
        _nwKrnOutPrintfI("Deserialize: not the same class [file:%s != %s]\n", text, object->GetCD()->m_sName.c_str());
        return false;
    }
    object->m_Flags = (unsigned char)(object->m_Flags | FLAG_DESERIALIZING);
    char *buffer = new char[0x400];
    String name;
    String className;
    String displayName;
    String lastDisplayName;
    int count = stream->ReadInt32();
    long long capacity = 0x400;
    for (int i = 0; i < count; i++) {
        stream->ReadString(text);
        name = text;
        if (text[0] == '\0')
            continue;
        if (stream->ReadInt8() != 0) {
            stream->ReadString(text);
            className = text;
            stream->ReadString(text);
            displayName = text;
            stream->ReadString(text);
            lastDisplayName = text;
        }
        nw_property *property = object->FindProperty(name.c_str());
        if (property != nullptr && property->GetOwner() != nullptr &&
            property->GetOwner()->OnDeserializingProperty(stream, property))
            continue;
        long long size = (long long)stream->ReadInt32();
        if (capacity < size) {
            delete[] buffer;
            buffer = new char[(size_t)size];
            capacity = size;
        }
        stream->ReadBuffer(buffer, (int)(size & 0xffffffff));
        if (property != nullptr)
            property->FromBufferData(buffer, size);
    }
    delete[] buffer;
    object->m_Flags = (unsigned char)(object->m_Flags & 0xfb);
    object->OnDeserialized();
    object->m_Flags = (unsigned char)(object->m_Flags | FLAG_DESERIALIZED);
    return true;
}

// 0x35f9d4: makes an object of the class named at the stream's position and reads it
nwObject *nwObject::Deserialize(Stream *stream)
{
    int position = stream->Pos();
    char className[0x200];
    stream->ReadString(className);
    nwObject *object = (nwObject *)ClassLibrary::Instance()->InvokeConstructor(className);
    stream->Seek(Stream::SEEK_POS_BEGIN, position);
    Deserialize(stream, object);
    return object;
}

// ---------------------------------------------------------------- nw_property

// 0x2ef604
nw_property::nw_property()
{
    m_Flags = 0;
    m_pOwner = nullptr;
}

// 0x31fc50: copies the flags; the value is copied by the derived class (FromString here is nw_property's own,
// which does nothing). The owner is left unset, as in the game; AddProperty sets it.
nw_property::nw_property(const nw_property &other)
{
    String text = other.ToString();
    nw_property::FromString(text.c_str());
    m_Flags = other.m_Flags;
}

// 0x2ef620
void *nw_property::InstantiateClass()
{
    return new nw_property();
}

// 0x2b1e58
ClassDesc *nw_property::GetCD()
{
    return CD;
}

// 0x361690
bool nw_property::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359e1c
bool nw_property::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x338d2c: a delayed property takes itself off the kernel's list of delayed invalidations
nw_property::~nw_property()
{
    if ((m_Flags >> 9 & 1) != 0)
        Kernel::Root::m_pDelayedInvalidates.Remove(this);
}

// 0x328f0c
String nw_property::ToString() const
{
    return String("");
}

// 0x2b823c
void nw_property::FromString(const char *)
{
}

// 0x31fd04: the value as text, without a terminator (nothing allocated for an empty value)
void nw_property::ToBufferData(void **data, long long &size)
{
    String text = ToString();
    size = (long long)text.Length();
    if (size != 0) {
        *data = new char[(size_t)size];
        memcpy(*data, text.c_str(), (size_t)size);
    }
}

// 0x2b9884
void nw_property::FromBufferData(void *data, const long long &size)
{
    char *text = new char[(size_t)(size + 1)];
    if (size != 0)
        memcpy(text, data, (size_t)size);
    text[size] = '\0';
    FromString(text);
    delete[] text;
}

// 0x339df8: tells the owner; a delayed property whose owner is being read waits for the kernel's next frame
void nw_property::Invalidate()
{
    nwObject *owner = m_pOwner;
    if (owner != nullptr) {
        if ((m_Flags >> 9 & 1) != 0 && (owner->m_Flags >> 2 & 1) != 0) {
            Kernel::Root::AddDelayedInvalidate(this);
            return;
        }
        owner->m_Flags = (unsigned char)(owner->m_Flags | nwObject::FLAG_INVALIDATED);
        owner->OnPropertyChanged(this);
    }
}

// 0x2ef3c0: the member name, from the owner's class
String &nw_property::GetName()
{
    return m_pOwner->GetPropertyDesc(this)->m_sName;
}

// 0x2ef3e0
String &nw_property::GetDisplayName()
{
    return m_pOwner->GetPropertyDesc(this)->m_sDisplayName;
}

// 0x31fdc0: compares the values as text
bool nw_property::Equals(nw_property *other)
{
    String mine = ToString();
    String theirs = other->ToString();
    return mine.Equals(theirs);
}

// 0x2b822c
Array<String> *nw_property::GetTemporaryExtraStringValues()
{
    return nullptr;
}

// 0x2b8234
void nw_property::DeleteTemporaryExtraStringValues()
{
}

// 0x2b8238
void nw_property::SetTemporaryExtraStringValues(Array<String> *)
{
}

// 0x2ef71c
Array<String> &nw_property::GetExtraStringValues()
{
    return m_pOwner->GetPropertyDesc(this)->m_Values;
}

// 0x2ef740
void nw_property::SetOwner(void *owner)
{
    m_pOwner = (nwObject *)owner;
}

// 0x2ef748
nwObject *nw_property::GetOwner()
{
    return m_pOwner;
}

// 0x2efc50
void nw_property::SetEnabled(bool enabled)
{
    if (enabled)
        m_Flags = (unsigned short)(m_Flags & 0xff7f);
    else
        m_Flags = (unsigned short)(m_Flags | FLAG_DISABLED);
}

// 0x2efcd0
void nw_property::SetReadOnly(bool readOnly)
{
    unsigned short flags = (unsigned short)(m_Flags & 0xfffe);
    if (readOnly)
        flags = (unsigned short)(m_Flags | FLAG_READ_ONLY);
    m_Flags = flags;
}

// 0x2efcf0
void nw_property::SetVisible(bool visible)
{
    if (visible)
        m_Flags = (unsigned short)(m_Flags & 0xfffd);
    else
        m_Flags = (unsigned short)(m_Flags | FLAG_HIDDEN);
}

// ---------------------------------------------------------------- nw_property_string

// 0x339184
nw_property_string::nw_property_string()
{
    m_sValue = "";
}

// 0x338f90
nw_property_string::nw_property_string(const nw_property_string &other) : nw_property(other), m_sValue(other.m_sValue)
{
}

// 0x3391fc
void *nw_property_string::InstantiateClass()
{
    return new nw_property_string();
}

// 0x2b1eb8
ClassDesc *nw_property_string::GetCD()
{
    return CD;
}

// 0x361564
bool nw_property_string::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359d8c
bool nw_property_string::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x338d80
nw_property_string::~nw_property_string()
{
}

// 0x32f0ac
String nw_property_string::ToString() const
{
    return String(m_sValue);
}

// 0x32b820: invalidates only when the text changes
void nw_property_string::FromString(const char *text)
{
    if (!m_sValue.Equals(text)) {
        m_sValue = text;
        Invalidate();
    }
}

nw_property_string::operator String &()
{
    return m_sValue;
}

// 0x2f6770
const char *nw_property_string::c_str()
{
    return m_sValue.c_str();
}

nw_property_string &nw_property_string::operator=(const char *text)
{
    if (!m_sValue.Equals(text)) {
        m_sValue = text;
        Invalidate();
    }
    return *this;
}

nw_property_string &nw_property_string::operator=(const String &text)
{
    if (!m_sValue.Equals(text)) {
        m_sValue = text;
        Invalidate();
    }
    return *this;
}

nw_property_string &nw_property_string::operator=(const nw_property_string &other)
{
    if (!m_sValue.Equals(other.m_sValue)) {
        m_sValue = other.m_sValue;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_stringUTF8

// 0x339474
nw_property_stringUTF8::nw_property_stringUTF8()
{
    m_sValue = NamcoWorksApi::Types::StringUTF8::EmptyString;
}

// 0x3be03c
nw_property_stringUTF8::nw_property_stringUTF8(const nw_property_stringUTF8 &other) : nw_property(other), m_sValue(other.m_sValue)
{
}

// 0x3394ec
void *nw_property_stringUTF8::InstantiateClass()
{
    return new nw_property_stringUTF8();
}

// 0x2b1ec8
ClassDesc *nw_property_stringUTF8::GetCD()
{
    return CD;
}

// 0x361528
bool nw_property_stringUTF8::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359954
bool nw_property_stringUTF8::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x338f3c
nw_property_stringUTF8::~nw_property_stringUTF8()
{
}

// 0x3292bc
String nw_property_stringUTF8::ToString() const
{
    return String(m_sValue.c_str());
}

// 0x2d92d0: invalidates only when the text changes
void nw_property_stringUTF8::FromString(const char *text)
{
    if (!m_sValue.Equals(text)) {
        m_sValue = text;
        Invalidate();
    }
}

// 0x2f69e8
nw_property_stringUTF8::operator NamcoWorksApi::Types::StringUTF8 &()
{
    return m_sValue;
}

// 0x2f6a70
const char *nw_property_stringUTF8::c_str() const
{
    return m_sValue.c_str();
}

// 0x2f6778
nw_property_stringUTF8 &nw_property_stringUTF8::operator=(const char *text)
{
    if (!m_sValue.Equals(text)) {
        m_sValue = text;
        Invalidate();
    }
    return *this;
}

// 0x2f67d0
nw_property_stringUTF8 &nw_property_stringUTF8::operator=(const NamcoWorksApi::Types::StringUTF8 &text)
{
    if (!m_sValue.Equals(text)) {
        m_sValue = text;
        Invalidate();
    }
    return *this;
}

// 0x2f6928: compared as the String's characters, then converted
nw_property_stringUTF8 &nw_property_stringUTF8::operator=(const String &text)
{
    if (!m_sValue.Equals(text.c_str())) {
        m_sValue = text;
        Invalidate();
    }
    return *this;
}

// 0x2f698c
nw_property_stringUTF8 &nw_property_stringUTF8::operator=(const nw_property_stringUTF8 &other)
{
    if (!m_sValue.Equals(other.m_sValue)) {
        m_sValue = other.m_sValue;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_category

// 0x339274
nw_property_category::nw_property_category()
{
}

// 0x3392a0
void *nw_property_category::InstantiateClass()
{
    return new nw_property_category();
}

// 0x2b1ed8
ClassDesc *nw_property_category::GetCD()
{
    return CD;
}

// 0x3614ec
bool nw_property_category::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359d44
bool nw_property_category::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x338e88
nw_property_category::~nw_property_category()
{
}

// 0x2b827c: the category's name is its value
String &nw_property_category::GetName()
{
    return m_sValue;
}

// 0x2b8284
String &nw_property_category::GetDisplayName()
{
    return m_sValue;
}

// unlike nw_property_string, setting a category's name does not invalidate it
nw_property_category &nw_property_category::operator=(const char *text)
{
    if (!m_sValue.Equals(text))
        m_sValue = text;
    return *this;
}

nw_property_category &nw_property_category::operator=(const String &text)
{
    if (!m_sValue.Equals(text))
        m_sValue = text;
    return *this;
}

} } }

namespace NamcoWorks { namespace System { namespace Reflection {

using NamcoWorksApi::Types::String;

// ---------------------------------------------------------------- nw_property_int

ClassDesc *nw_property_int::CD;

// 0x2f1b14
nw_property_int::nw_property_int()
{
    m_iValue = 0;
    m_Flags |= FLAG_NUMBER;
}

// 0x2f1b94
nw_property_int::nw_property_int(const int &value)
{
    m_Flags |= FLAG_NUMBER;
    m_iValue = value;
}

// 0x2f1b50
void *nw_property_int::InstantiateClass()
{
    return new nw_property_int();
}

// 0x2b1e78
ClassDesc *nw_property_int::GetCD()
{
    return CD;
}

// 0x361618
bool nw_property_int::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3599e4
bool nw_property_int::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x338d4c
nw_property_int::~nw_property_int()
{
}

// 0x32acd8
String nw_property_int::ToString() const
{
    return String(m_iValue);
}

// 0x328fd8: "" reads as 0
void nw_property_int::FromString(const char *text)
{
    String value(text);
    int number = 0;
    if (value.Length() != 0)
        number = value.ToInt();
    if (number != m_iValue) {
        m_iValue = number;
        Invalidate();
    }
}

// 0x2f1bdc
nw_property_int::operator int()
{
    return m_iValue;
}

// 0x2f532c
nw_property_int &nw_property_int::operator=(int value)
{
    if (m_iValue != value) {
        m_iValue = value;
        Invalidate();
    }
    return *this;
}

// 0x2f582c: only the value is copied
nw_property_int &nw_property_int::operator=(const nw_property_int &other)
{
    if (m_iValue != other.m_iValue) {
        m_iValue = other.m_iValue;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_resource

ClassDesc *nw_property_resource::CD;

// 0x3392e4
nw_property_resource::nw_property_resource()
{
}

// 0x339310
void *nw_property_resource::InstantiateClass()
{
    return new nw_property_resource();
}

// 0x2b1ef8
ClassDesc *nw_property_resource::GetCD()
{
    return CD;
}

// 0x361474
bool nw_property_resource::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359cfc
bool nw_property_resource::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x338e20
nw_property_resource::~nw_property_resource()
{
}

// 0x32b9b4
void nw_property_resource::FromString(const char *text)
{
    if (!m_sValue.Equals(text)) {
        m_sValue = text;
        Invalidate();
    }
}

// 0x3326fc
nw_property_resource &nw_property_resource::operator=(char *text)
{
    String value(text);
    if (!m_sValue.Equals(value)) {
        m_sValue = value;
        Invalidate();
    }
    return *this;
}

// 0x3327b0
nw_property_resource &nw_property_resource::operator=(String text)
{
    if (!m_sValue.Equals(text)) {
        m_sValue = text;
        Invalidate();
    }
    return *this;
}

// 0x332808
nw_property_resource &nw_property_resource::operator=(const nw_property_resource &other)
{
    if (!m_sValue.Equals(other.m_sValue)) {
        m_sValue = other.m_sValue;
        Invalidate();
    }
    return *this;
}

} } }

namespace NamcoWorks { namespace System { namespace Reflection {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::Array;

// ---------------------------------------------------------------- nw_property_enum

ClassDesc *nw_property_enum::CD;

// 0x339050
nw_property_enum::nw_property_enum()
{
    m_pItems = new Array<String>();
    m_bOwnsItems = true;
    m_iValue = 0;
    m_Flags |= FLAG_NUMBER;
}

// 0x339108
nw_property_enum::nw_property_enum(const int &value)
{
    m_pItems = new Array<String>();
    m_bOwnsItems = true;
    m_Flags |= FLAG_NUMBER;
    m_iValue = value;
}

// 0x37ffa0: the value is the first of the list
nw_property_enum::nw_property_enum(const char *names, const int *values)
{
    m_pItems = new Array<String>();
    m_bOwnsItems = true;
    m_iValue = 0;   // left unset by the game; SetItemValues sets it
    m_Flags |= FLAG_NUMBER;
    SetItemNames(names);
    SetItemValues(values);
}

// 0x3390c4
void *nw_property_enum::InstantiateClass()
{
    return new nw_property_enum();
}

// 0x2b1e88
ClassDesc *nw_property_enum::GetCD()
{
    return CD;
}

// 0x3615dc
bool nw_property_enum::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359dd4
bool nw_property_enum::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3805c4
nw_property_enum::~nw_property_enum()
{
    DeleteTemporaryExtraStringValues();
}

// 0x32f038: the name of the current value, "" when it has none
String nw_property_enum::ToString() const
{
    nw_property_enum *self = const_cast<nw_property_enum *>(this);
    Array<String> &items = self->GetExtraStringValues();
    if (items.m_nCount != 0) {
        int index = self->FindValue(m_iValue);
        if (-1 < index)
            return String(items[index]);
    }
    return String("");
}

// 0x32917c: by name. An unknown name reads the entry before the values (the last name).
void nw_property_enum::FromString(const char *text)
{
    Array<String> &items = GetExtraStringValues();
    int count = items.m_nCount;
    int index = FindValueByName(text);
    int value = items[count / 2 + index].ToInt();
    if (value != m_iValue) {
        m_iValue = value;
        Invalidate();
    }
}

// 0x2b8240
Array<String> *nw_property_enum::GetTemporaryExtraStringValues()
{
    return m_pItems;
}

// 0x380530: only a list of its own
void nw_property_enum::DeleteTemporaryExtraStringValues()
{
    if (m_bOwnsItems && m_pItems != nullptr) {
        delete m_pItems;
        m_pItems = nullptr;
    }
}

// 0x2b8248: from now on the list belongs to someone else (the class)
void nw_property_enum::SetTemporaryExtraStringValues(Array<String> *values)
{
    DeleteTemporaryExtraStringValues();
    m_bOwnsItems = false;
    m_pItems = values;
}

// 0x2f5868: its own list while that has entries, else the class's
Array<String> *nw_property_enum::GetItemNamesAndValues()
{
    if (m_pItems != nullptr && m_pItems->m_nCount != 0)
        return m_pItems;
    return &GetExtraStringValues();
}

// 0x39fc48
Array<String> nw_property_enum::GetItemNames()
{
    Array<String> *items = GetItemNamesAndValues();
    Array<String> names;
    String *source = nullptr;
    if (items->m_nCount != 0)
        source = &(*items)[0];
    int count = items->m_nCount / 2;
    if (names.m_nCount < count)
        names.Resize((unsigned int)count);
    for (int i = 0; i < count; i++)
        names[i] = source[i];
    return names;
}

// 0x33f77c: from the class's list
Array<int> nw_property_enum::GetItemValues()
{
    Array<int> values;
    Array<String> &items = GetExtraStringValues();
    for (int i = items.m_nCount / 2; i < items.m_nCount; i++) {
        int value = items[i].ToInt();
        values.Add(value);
    }
    return values;
}

// 0x37e318: ';' separated
void nw_property_enum::SetItemNames(const char *names)
{
    NamcoWorksApi::Split(String(names), ";", *m_pItems);
}

// 0x37febc
void nw_property_enum::AddItemValue(const int &value)
{
    m_pItems->Add(String(value));
}

// 0x37ff3c: one value per name already set; the first becomes the value
void nw_property_enum::SetItemValues(const int *values)
{
    int count = m_pItems->m_nCount;
    const int *value = values;
    for (int i = 0; i < count; i++, value++)
        AddItemValue(*value);
    m_iValue = *values;
}

// 0x380038
void nw_property_enum::SetItemValues(const int &v1)
{
    m_pItems->Add(String(v1));
}

// 0x38003c
void nw_property_enum::SetItemValues(const int &v1, const int &v2)
{
    AddItemValue(v1);
    AddItemValue(v2);
}

// 0x3800e8
void nw_property_enum::SetItemValues(const int &v1, const int &v2, const int &v3)
{
    AddItemValue(v1);
    AddItemValue(v2);
    AddItemValue(v3);
}

// 0x380128
void nw_property_enum::SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4)
{
    AddItemValue(v1);
    AddItemValue(v2);
    AddItemValue(v3);
    AddItemValue(v4);
}

// 0x38017c
void nw_property_enum::SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4, const int &v5)
{
    AddItemValue(v1);
    AddItemValue(v2);
    AddItemValue(v3);
    AddItemValue(v4);
    AddItemValue(v5);
}

// 0x3801e4
void nw_property_enum::SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4, const int &v5, const int &v6)
{
    AddItemValue(v1);
    AddItemValue(v2);
    AddItemValue(v3);
    AddItemValue(v4);
    AddItemValue(v5);
    AddItemValue(v6);
}

// 0x380260
void nw_property_enum::SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4, const int &v5, const int &v6,
                                     const int &v7)
{
    AddItemValue(v1);
    AddItemValue(v2);
    AddItemValue(v3);
    AddItemValue(v4);
    AddItemValue(v5);
    AddItemValue(v6);
    AddItemValue(v7);
}

// 0x3802f0
void nw_property_enum::SetItemValues(const int &v1, const int &v2, const int &v3, const int &v4, const int &v5, const int &v6,
                                     const int &v7, const int &v8)
{
    AddItemValue(v1);
    AddItemValue(v2);
    AddItemValue(v3);
    AddItemValue(v4);
    AddItemValue(v5);
    AddItemValue(v6);
    AddItemValue(v7);
    AddItemValue(v8);
}

// 0x380068: Yes 1, No 0
void nw_property_enum::SetYesNo()
{
    SetItemNames("Yes;No");
    int values[2] = { 1, 0 };
    SetItemValues(values[0], values[1]);
}

// 0x3800a8: Enabled 1, Disabled 0
void nw_property_enum::SetEnabledDisabled()
{
    SetItemNames("Enabled;Disabled");
    int values[2] = { 1, 0 };
    SetItemValues(values[0], values[1]);
}

// 0x3227dc: the position of a value, -1 when it is not in the list
int nw_property_enum::FindValue(const int &value)
{
    Array<String> *items = GetItemNamesAndValues();
    for (int i = items->m_nCount / 2; i < items->m_nCount; i++) {
        if ((*items)[i].ToInt() == value)
            return i - items->m_nCount / 2;
    }
    return -1;
}

// 0x329088: the position of a name (exact case), -1 when it is not in the list or the name is null
int nw_property_enum::FindValueByName(const char *name)
{
    if (name == nullptr)
        return -1;
    String copy(name);
    Array<String> *items = GetItemNamesAndValues();
    for (int i = 0; i < items->m_nCount / 2; i++) {
        if (strcmp(name, (*items)[i].c_str()) == 0)
            return i;
    }
    return -1;
}

// 0x2f5884
nw_property_enum::operator int()
{
    return m_iValue;
}

// 0x322868: any value is taken, whether it is in the list or not (the game looks it up and ignores the result)
nw_property_enum &nw_property_enum::operator=(int value)
{
    FindValue(value);
    if (m_iValue != value) {
        m_iValue = value;
        Invalidate();
    }
    return *this;
}

// 0x2f5948: only the value is copied
nw_property_enum &nw_property_enum::operator=(const nw_property_enum &other)
{
    if (m_iValue != other.m_iValue) {
        m_iValue = other.m_iValue;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_bool

ClassDesc *nw_property_bool::CD;

// 0x3811a8
nw_property_bool::nw_property_bool()
{
    SetYesNo();
}

// 0x3811f8
void *nw_property_bool::InstantiateClass()
{
    return new nw_property_bool();
}

// 0x2b1e98
ClassDesc *nw_property_bool::GetCD()
{
    return CD;
}

// 0x357d4c
bool nw_property_bool::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357d04
bool nw_property_bool::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3805f8
nw_property_bool::~nw_property_bool()
{
}

// 0x2f5984
nw_property_bool::operator bool()
{
    return m_iValue != 0;
}

// 0x2f6348
nw_property_bool &nw_property_bool::operator=(bool value)
{
    if ((unsigned int)m_iValue != (unsigned int)value) {
        m_iValue = (int)value;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- class plumbing of the properties below

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Math::Vector2;
using NamcoWorksApi::Math::Vector3;

ClassDesc *nw_property_float::CD;

// 0x2efd54
void *nw_property_float::InstantiateClass()
{
    return new nw_property_float();
}

// 0x2b1e68
ClassDesc *nw_property_float::GetCD()
{
    return CD;
}

// 0x361654
bool nw_property_float::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359a2c
bool nw_property_float::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

ClassDesc *nw_property_int_hexa::CD;

// 0x2f7384
void *nw_property_int_hexa::InstantiateClass()
{
    return new nw_property_int_hexa();
}

// 0x2b1f78
ClassDesc *nw_property_int_hexa::GetCD()
{
    return CD;
}

// 0x361294
bool nw_property_int_hexa::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359714
bool nw_property_int_hexa::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

ClassDesc *nw_property_check::CD;

// 0x2f66a0
void *nw_property_check::InstantiateClass()
{
    return new nw_property_check();
}

// 0x2b1ea8
ClassDesc *nw_property_check::GetCD()
{
    return CD;
}

// 0x3615a0
bool nw_property_check::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35999c
bool nw_property_check::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

ClassDesc *nw_property_color::CD;

// 0x339688
void *nw_property_color::InstantiateClass()
{
    return new nw_property_color();
}

// 0x2b1f18
ClassDesc *nw_property_color::GetCD()
{
    return CD;
}

// 0x3613fc
bool nw_property_color::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3598c4
bool nw_property_color::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

ClassDesc *nw_property_list::CD;

// 0x3164e4
void *nw_property_list::InstantiateClass()
{
    return new nw_property_list();
}

// 0x2b1f98
ClassDesc *nw_property_list::GetCD()
{
    return CD;
}

// 0x361258
bool nw_property_list::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3596cc
bool nw_property_list::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

ClassDesc *nw_property_object::CD;

// 0x2f6ab0
void *nw_property_object::InstantiateClass()
{
    return new nw_property_object();
}

// 0x2b1ee8
ClassDesc *nw_property_object::GetCD()
{
    return CD;
}

// 0x3614b0
bool nw_property_object::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35990c
bool nw_property_object::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

ClassDesc *nw_property_int_array::CD;

// 0x316658
void *nw_property_int_array::InstantiateClass()
{
    return new nw_property_int_array();
}

// 0x2b1f28
ClassDesc *nw_property_int_array::GetCD()
{
    return CD;
}

// 0x3613c0
bool nw_property_int_array::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35987c
bool nw_property_int_array::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

ClassDesc *nw_property_string_array::CD;

// 0x316468
void *nw_property_string_array::InstantiateClass()
{
    return new nw_property_string_array();
}

// 0x2b1f38
ClassDesc *nw_property_string_array::GetCD()
{
    return CD;
}

// 0x361384
bool nw_property_string_array::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359834
bool nw_property_string_array::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

ClassDesc *nw_property_string_list::CD;

// 0x339430
void *nw_property_string_list::InstantiateClass()
{
    return new nw_property_string_list();
}

// 0x2b1f88
ClassDesc *nw_property_string_list::GetCD()
{
    return CD;
}

// 0x359690
bool nw_property_string_list::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359648
bool nw_property_string_list::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}


// ---------------------------------------------------------------- nw_property_float

// 0x2efd14
nw_property_float::nw_property_float()
{
    m_Flags |= FLAG_NUMBER;
    m_fValue = 0.0f;
}

// 0x2efd98
nw_property_float::nw_property_float(const float &value)
{
    m_Flags |= FLAG_NUMBER;
    m_fValue = value;
}

nw_property_float::~nw_property_float()
{
}

// 0x32aef4: three decimals
String nw_property_float::ToString() const
{
    return String(m_fValue);
}

// 0x328f3c
void nw_property_float::FromString(const char *text)
{
    String copy(text);
    float value = copy.ToFloat();
    if (value != m_fValue) {
        m_fValue = value;
        Invalidate();
    }
}

// 0x2efde0
nw_property_float::operator float()
{
    return m_fValue;
}

// 0x2f174c
nw_property_float &nw_property_float::operator=(float value)
{
    if (m_fValue != value) {
        m_fValue = value;
        Invalidate();
    }
    return *this;
}

// 0x2f1870: only the value is copied
nw_property_float &nw_property_float::operator=(const nw_property_float &other)
{
    if (m_fValue != other.m_fValue) {
        m_fValue = other.m_fValue;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_int_hexa

// 0x2f7354
nw_property_int_hexa::nw_property_int_hexa()
{
    m_iValue = 0;
}

// 0x2f73c8
nw_property_int_hexa::nw_property_int_hexa(const int &value)
{
    m_iValue = value;
}

nw_property_int_hexa::~nw_property_int_hexa()
{
}

// 0x32694c: "0x" and upper-case digits
String nw_property_int_hexa::ToString() const
{
    String text;
    text.Printf("0x%x", (unsigned int)m_iValue);
    text.ToUpperCase();
    text[1] = 'x';
    return text;
}

// 0x329420: read with String::ToInt, so the "0x" text ToString writes comes back as 0; empty text is 0
void nw_property_int_hexa::FromString(const char *text)
{
    String copy(text);
    int value = 0;
    if (copy.Length() != 0)
        value = copy.ToInt();
    if (value != m_iValue) {
        m_iValue = value;
        Invalidate();
    }
}

// 0x2f7404
nw_property_int_hexa::operator int()
{
    return m_iValue;
}

// 0x2f740c
nw_property_int_hexa &nw_property_int_hexa::operator=(int value)
{
    if (m_iValue != value) {
        m_iValue = value;
        Invalidate();
    }
    return *this;
}

// 0x2f7444
nw_property_int_hexa &nw_property_int_hexa::operator=(const nw_property_int_hexa &other)
{
    if (m_iValue != other.m_iValue) {
        m_iValue = other.m_iValue;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_check

// 0x2f6670
nw_property_check::nw_property_check()
{
    m_bValue = false;
}

// 0x2f66e4: the value and the read-only flag
nw_property_check::nw_property_check(const nw_property_check &other) : nw_property()
{
    m_bValue = other.m_bValue;
    if ((other.m_Flags & FLAG_READ_ONLY) != 0)
        m_Flags |= FLAG_READ_ONLY;
}

nw_property_check::~nw_property_check()
{
}

// 0x3291f4
String nw_property_check::ToString() const
{
    return String(m_bValue ? "T" : "F");
}

// 0x329238: anything but "T" is false; not invalidated
void nw_property_check::FromString(const char *text)
{
    String copy(text);
    m_bValue = copy.Equals("T");
}

// 0x2f6734
nw_property_check::operator bool()
{
    return m_bValue;
}

// 0x2f673c
void nw_property_check::Toggle()
{
    m_bValue = !m_bValue;
}

// 0x2f674c
void nw_property_check::operator=(bool value)
{
    m_bValue = value;
}

// 0x2f6754: the value and all the flags
void nw_property_check::operator=(const nw_property_check &other)
{
    m_bValue = other.m_bValue;
    m_Flags = other.m_Flags;
}

// ---------------------------------------------------------------- nw_property_color

// 0x339624
nw_property_color::nw_property_color()
{
    m_Value = Color::WHITE;
}

// 0x3396cc
nw_property_color::nw_property_color(const Color &value)
{
    m_Value = value;
}

nw_property_color::~nw_property_color()
{
}

// 0x3267c0
String nw_property_color::ToString() const
{
    String text;
    text.Printf("%d, %d, %d, %d", (unsigned int)m_Value.r, (unsigned int)m_Value.g, (unsigned int)m_Value.b,
                (unsigned int)m_Value.a);
    return text;
}

// 0x2d7568: missing components stay 255; each is cut to its low byte
void nw_property_color::FromString(const char *text)
{
    int red = 0xff, green = 0xff, blue = 0xff, alpha = 0xff;
    if (text != nullptr && *text != '\0')
        sscanf(text, "%d, %d, %d, %d", &red, &green, &blue, &alpha);
    unsigned char r = (unsigned char)red, g = (unsigned char)green, b = (unsigned char)blue, a = (unsigned char)alpha;
    Color value(r, g, b, a);
    if (m_Value != value) {
        m_Value = value;
        Invalidate();
    }
}

// 0x2f6c98
nw_property_color::operator const Color()
{
    return Color(m_Value);
}

// 0x2f6ce8
nw_property_color &nw_property_color::operator=(Color value)
{
    if (m_Value != value) {
        m_Value = value;
        Invalidate();
    }
    return *this;
}

// 0x2f6f70
nw_property_color &nw_property_color::operator=(const nw_property_color &other)
{
    if (m_Value != other.m_Value) {
        m_Value = other.m_Value;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_list

// 0x3164ac
nw_property_list::nw_property_list()
{
    m_iIndex = 0;
}

// 0x316528: nothing of the other list is taken
nw_property_list::nw_property_list(const nw_property_list *)
{
    m_iIndex = 0;
}

// 0x382648
nw_property_list::nw_property_list(const char *values)
{
    m_iIndex = 0;
    SetValues(values);
}

nw_property_list::~nw_property_list()
{
}

// 0x32f280
String nw_property_list::ToString() const
{
    if (m_iIndex == -1)
        return String("error");
    return String(m_Values[m_iIndex]);
}

// 0x3173dc: a name not in the list sets the index to -1
void nw_property_list::FromString(const char *text)
{
    int index = FindValue(text);
    if (index != m_iIndex) {
        m_iIndex = index;
        Invalidate();
    }
}

// 0x2f7480
Array<String> *nw_property_list::GetValues()
{
    return &m_Values;
}

// 0x37e39c: added to the values already there
void nw_property_list::SetValues(const char *values)
{
    String text(values);
    NamcoWorksApi::Split(text, ";", m_Values);
}

// 0x317348
int nw_property_list::FindValue(const char *value)
{
    for (int i = 0; i < m_Values.m_nCount; i++) {
        if (m_Values[i].Equals(value))
            return i;
    }
    return -1;
}

// 0x3173b4
int nw_property_list::FindValue(String value)
{
    return FindValue(value.c_str());
}

// 0x2f7488
nw_property_list::operator String()
{
    return ToString();
}

// 0x317504
nw_property_list &nw_property_list::operator=(const char *value)
{
    int index = FindValue(value);
    if (index != m_iIndex) {
        m_iIndex = index;
        Invalidate();
    }
    return *this;
}

// 0x317544
nw_property_list &nw_property_list::operator=(char *value)
{
    int index = FindValue(value);
    if (index != m_iIndex) {
        m_iIndex = index;
        Invalidate();
    }
    return *this;
}

// 0x32f2d0
nw_property_list &nw_property_list::operator=(String value)
{
    int index = FindValue(String(value));
    if (index != m_iIndex) {
        m_iIndex = index;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_object

// 0x2f6a78
nw_property_object::nw_property_object()
{
    m_pObject = nullptr;
    m_pObjectClass = nullptr;
    m_bOwnsObject = false;
}

// 0x339530: the object must not be null
nw_property_object::nw_property_object(nwObject *object)
{
    m_pObject = object;
    m_pObjectClass = object->GetCD();
    m_bOwnsObject = false;
}

// 0x33959c
nw_property_object::~nw_property_object()
{
    if (m_bOwnsObject && m_pObject != nullptr) {
        delete m_pObject;
        m_pObject = nullptr;
    }
}

// 0x3292ec
String nw_property_object::ToString() const
{
    if (m_pObject == nullptr)
        return String("(none)");
    return m_pObject->GetDescription();
}

// 0x2ba99c: only empty text does anything: it forgets the object without deleting it
void nw_property_object::FromString(const char *text)
{
    if (text == nullptr || *text == '\0') {
        m_pObject = nullptr;
        Invalidate();
    }
}

// 0x2efb8c: the object serialized; nothing for no object
void nw_property_object::ToBufferData(void **data, long long &size)
{
    if (m_pObject == nullptr) {
        size = 0;
        return;
    }
    MemStream stream;
    stream.Open(Stream::OPEN_READWRITE);
    nwObject::Serialize(m_pObject, &stream);
    stream.Seek(Stream::SEEK_POS_BEGIN, 0);
    size = stream.Size();
    *data = new char[size];
    stream.ReadBuffer(*data, (int)size);
    stream.Close();
}

// 0x35fdbc: no data deletes the object (owned or not); otherwise a new object is read. Invalidated either way.
void nw_property_object::FromBufferData(void *data, const long long &size)
{
    if (size == 0) {
        if (m_pObject != nullptr) {
            delete m_pObject;
            m_pObject = nullptr;
        }
    } else {
        MemStream stream(data, (unsigned long long)size);
        stream.Open(Stream::OPEN_READWRITE);
        stream.WriteBuffer(data, (int)size);
        stream.Seek(Stream::SEEK_POS_BEGIN, 0);
        if (m_bOwnsObject && m_pObject != nullptr) {
            delete m_pObject;
            m_pObject = nullptr;
        }
        m_pObject = nwObject::Deserialize(&stream);
        stream.Close();
    }
    Invalidate();
}

// 0x32f230: the class name of the object
String nw_property_object::GetDescription()
{
    if (m_pObject == nullptr)
        return String("");
    return String(m_pObject->GetCD()->m_sName);
}

// 0x2f6af4
nw_property_object &nw_property_object::operator=(nwObject *object)
{
    if (m_pObject != object) {
        if (m_pObject != nullptr && m_bOwnsObject)
            delete m_pObject;
        m_pObject = object;
        if (object == nullptr)
            m_pObjectClass = nullptr;
        else
            m_pObjectClass = object->GetCD();
        Invalidate();
    }
    return *this;
}

// 0x2f6c28: the object is shared, not copied
nw_property_object &nw_property_object::operator=(const nw_property_object &other)
{
    if (m_pObject != other.m_pObject) {
        if (m_pObject != nullptr && m_bOwnsObject) {
            delete m_pObject;
            m_pObject = nullptr;
        }
        m_pObject = other.m_pObject;
        m_pObjectClass = other.m_pObjectClass;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_int_array

// 0x316618
nw_property_int_array::nw_property_int_array()
{
    m_Flags |= FLAG_READ_ONLY;
}

nw_property_int_array::~nw_property_int_array()
{
}

// 0x336b2c
String nw_property_int_array::ToString() const
{
    if (m_Values.m_nCount == 0)
        return String("<no values in list>");
    String text;
    for (int i = 0; i < m_Values.m_nCount; i++) {
        text += String(m_Values[i]);
        if (i < m_Values.m_nCount - 1)
            text += String(", ");
    }
    return String(text);
}

// 0x33f820: comma-separated numbers
void nw_property_int_array::FromString(const char *text)
{
    m_Values.Resize(0);
    String rest(text);
    if (!rest.Equals("<no values in list>")) {
        while (rest.Length() > 0) {
            int comma = rest.Find(",");
            if (comma < 0) {
                int value = rest.ToInt();
                m_Values.Add(value);
                break;
            }
            int value = rest.Substring(0, (unsigned int)comma).ToInt();
            m_Values.Add(value);
            rest.Delete(0, (unsigned int)(comma + 1));
        }
    }
    Invalidate();
}

// 0x2b9948: the raw ints; nothing is allocated for an empty array
void nw_property_int_array::ToBufferData(void **data, long long &size)
{
    size = (long long)m_Values.m_nCount * 4;
    if (size > 0) {
        *data = new char[size];
        memcpy(*data, &m_Values[0], (size_t)size);
    }
}

// 0x33ea6c: grows the array to fit but never shrinks it
void nw_property_int_array::FromBufferData(void *data, const long long &size)
{
    int count = (int)((unsigned long long)size >> 2);
    if (m_Values.m_nCount < count)
        m_Values.Resize((unsigned int)count);
    for (int i = 0; i < count; i++)
        memcpy(&m_Values[i], (char *)data + i * 4, 4);
    Invalidate();
}

// ---------------------------------------------------------------- nw_property_string_array

// 0x316428
nw_property_string_array::nw_property_string_array()
{
    m_Flags |= FLAG_READ_ONLY;
}

nw_property_string_array::~nw_property_string_array()
{
}

// 0x336c8c: joined with ";". The game reads the item before the first for an empty array; the port gives "".
String nw_property_string_array::ToString() const
{
    String text;
    int last = m_Values.m_nCount - 1;
    if (last < 0)
        return text;
    for (int i = 0; i < last; i++) {
        text += m_Values[i];
        text += String(";");
    }
    text += m_Values[last];
    return text;
}

// 0x2b828c: does nothing
void nw_property_string_array::FromString(const char *)
{
}

// 0x2d7f68: a 16-bit count, then each string
void nw_property_string_array::ToBufferData(void **data, long long &size)
{
    MemStream *stream = new MemStream();
    stream->Open(Stream::OPEN_READWRITE);
    stream->WriteInt16((short)m_Values.m_nCount);
    for (int i = 0; i < m_Values.m_nCount; i++)
        stream->WriteString(m_Values[i].c_str());
    stream->Seek(Stream::SEEK_POS_BEGIN, 0);
    size = stream->Size();
    *data = new char[size];
    stream->ReadBuffer(*data, (int)size);
    delete stream;
}

// 0x3a067c: not invalidated
void nw_property_string_array::FromBufferData(void *data, const long long &size)
{
    MemStream *stream = new MemStream(data, (unsigned long long)size);
    stream->Open(Stream::OPEN_READ);
    short count = stream->ReadInt16();
    char *text = new char[size];
    m_Values.Resize(0);
    for (int i = 0; i < count; i++) {
        stream->ReadString(text);
        m_Values.Add(String(text));
    }
    delete[] text;
    delete stream;
}

// ---------------------------------------------------------------- nw_property_string_list

// 0x3393d8: "..." stands for an empty list
nw_property_string_list::nw_property_string_list()
{
    m_sValue = "...";
}

nw_property_string_list::~nw_property_string_list()
{
}

// 0x337a68: items end with ";"; an item already found in the text is not added again
void nw_property_string_list::AddItem(const char *item)
{
    if (m_sValue.Equals("..."))
        m_sValue.SetLength(0);
    if (m_sValue.Find(item) < 0) {
        m_sValue += String(item) + String(";");
        Invalidate();
    }
}

// 0x3259fc
void nw_property_string_list::RemoveItem(const char *item)
{
    int position = m_sValue.Find(item);
    if (position >= 0) {
        m_sValue.Delete((unsigned int)position, (unsigned int)strlen(item) + 1);
        Invalidate();
    }
}

// 0x3a0644
void nw_property_string_list::GetItems(Array<String> &items)
{
    items.Resize(0);
    NamcoWorksApi::Split(m_sValue, ";", items);
}

// ---------------------------------------------------------------- nw_property_vector2

ClassDesc *nw_property_vector2::CD;

// 0x339798
void *nw_property_vector2::InstantiateClass()
{
    return new nw_property_vector2();
}

// 0x2b1f58
ClassDesc *nw_property_vector2::GetCD()
{
    return CD;
}

// 0x36130c
bool nw_property_vector2::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3597a4
bool nw_property_vector2::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

nw_property_vector2::~nw_property_vector2()
{
}

// 0x339730
nw_property_vector2::nw_property_vector2()
{
    m_Value = Vector2(0.0f, 0.0f);
}

// 0x3397dc
nw_property_vector2::nw_property_vector2(const Vector2 &value)
{
    m_Value = value;
}

// 0x32687c
String nw_property_vector2::ToString() const
{
    String text;
    text.Printf("%.3f, %.3f", (double)m_Value.x, (double)m_Value.y);
    return text;
}

// 0x2d1b00: the game reads into uninitialised values, so text with fewer numbers sets the rest to whatever was on
// the stack; they are 0 here
void nw_property_vector2::FromString(const char *text)
{
    float x = 0.0f, y = 0.0f;
    sscanf(text, "%f, %f", &x, &y);
    Vector2 value(x, y);
    if (m_Value != value) {
        m_Value = value;
        Invalidate();
    }
}

// 0x2f6fcc
nw_property_vector2::operator Vector2()
{
    return Vector2(m_Value.x, m_Value.y);
}

// 0x2f6fe4
nw_property_vector2 &nw_property_vector2::operator=(Vector2 value)
{
    if (m_Value != value) {
        m_Value = value;
        Invalidate();
    }
    return *this;
}

// 0x2f710c
nw_property_vector2 &nw_property_vector2::operator=(const nw_property_vector2 &other)
{
    if (m_Value != other.m_Value) {
        m_Value = other.m_Value;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_vector3

ClassDesc *nw_property_vector3::CD;

// 0x3398a8
void *nw_property_vector3::InstantiateClass()
{
    return new nw_property_vector3();
}

// 0x2b1f68
ClassDesc *nw_property_vector3::GetCD()
{
    return CD;
}

// 0x3612d0
bool nw_property_vector3::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35975c
bool nw_property_vector3::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

nw_property_vector3::~nw_property_vector3()
{
}

// 0x339840
nw_property_vector3::nw_property_vector3()
{
    m_Value = Vector3::ZERO;
}

// 0x3398ec
nw_property_vector3::nw_property_vector3(const Vector3 &value)
{
    m_Value = value;
}

// 0x3268e0
String nw_property_vector3::ToString() const
{
    String text;
    text.Printf("%.3f, %.3f, %.3f", (double)m_Value.x, (double)m_Value.y, (double)m_Value.z);
    return text;
}

// 0x2d2d18: as nw_property_vector2::FromString, missing numbers are 0 here
void nw_property_vector3::FromString(const char *text)
{
    float x = 0.0f, y = 0.0f, z = 0.0f;
    sscanf(text, "%f, %f, %f", &x, &y, &z);
    Vector3 value(x, y, z);
    if (m_Value != value) {
        m_Value = value;
        Invalidate();
    }
}

// 0x2f7168
nw_property_vector3::operator Vector3()
{
    return Vector3(m_Value.x, m_Value.y, m_Value.z);
}

// 0x2f718c
nw_property_vector3 &nw_property_vector3::operator=(Vector3 value)
{
    if (m_Value != value) {
        m_Value = value;
        Invalidate();
    }
    return *this;
}

// 0x2f72f8
nw_property_vector3 &nw_property_vector3::operator=(const nw_property_vector3 &other)
{
    if (m_Value != other.m_Value) {
        m_Value = other.m_Value;
        Invalidate();
    }
    return *this;
}

// ---------------------------------------------------------------- nw_property_vector3_array

ClassDesc *nw_property_vector3_array::CD;

// 0x316c68
void *nw_property_vector3_array::InstantiateClass()
{
    return new nw_property_vector3_array();
}

// 0x2b1f48
ClassDesc *nw_property_vector3_array::GetCD()
{
    return CD;
}

// 0x361348
bool nw_property_vector3_array::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3597ec
bool nw_property_vector3_array::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

nw_property_vector3_array::~nw_property_vector3_array()
{
}

// 0x316c28
nw_property_vector3_array::nw_property_vector3_array()
{
    m_Flags |= FLAG_READ_ONLY;
}

// 0x326824
String nw_property_vector3_array::ToString() const
{
    String text;
    text.Printf("Vector3[%d]", (unsigned int)m_Values.m_nCount);
    return text;
}

// 0x2b8290: does nothing
void nw_property_vector3_array::FromString(const char *)
{
}

// 0x2b99b0: the raw vectors, 12 bytes each; allocated even when empty
void nw_property_vector3_array::ToBufferData(void **data, long long &size)
{
    int count = m_Values.m_nCount;
    size = (long long)count * 12;
    *data = new char[size];
    if (size > 0)
        memcpy(*data, &m_Values[0], (size_t)size);
}

// 0x377d14: grows the array to fit but never shrinks it
void nw_property_vector3_array::FromBufferData(void *data, const long long &size)
{
    int count = (int)((unsigned long long)size / 12);
    if (m_Values.m_nCount < count)
        m_Values.Resize((unsigned int)count);
    for (int i = 0; i < count; i++)
        m_Values[i] = Vector3((const float *)((char *)data + i * 12));
    Invalidate();
}

} } }
