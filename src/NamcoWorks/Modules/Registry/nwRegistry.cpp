// NamcoWorks::Modules::Registry, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Modules/Registry/nwRegistry.h"
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/IO/FileSystem.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"

namespace NamcoWorks { namespace Modules { namespace Registry {

using NamcoWorksApi::Streams::DiskFileStream;
using NamcoWorksApi::Streams::MemStream;
using NamcoWorksApi::Streams::Stream;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Resources::ResourceManager;

nwRegistry *nwRegistry::m_pKernelModuleInst;
ClassDesc *nwRegistry::CD;

// 0x31fc00
nwRegistryKey::~nwRegistryKey()
{
    if (m_pStream != nullptr) {
        delete m_pStream;
        m_pStream = nullptr;
    }
}

// 0x36533c
nwRegistry::nwRegistry()
{
    m_bModified = false;
    m_pKernelModuleInst = this;
}

// 0x365484: the keys are not deleted (Stop deletes them)
nwRegistry::~nwRegistry()
{
    m_pKernelModuleInst = nullptr;
}

// 0x3653c4
void *nwRegistry::InstantiateClass()
{
    return new nwRegistry();
}

// 0x2b4068
ClassDesc *nwRegistry::GetCD()
{
    return CD;
}

// 0x361834
bool nwRegistry::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358fd0
bool nwRegistry::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x328e7c
String nwRegistry::GetDescription()
{
    return String("nwRegistry");
}

// 0x36f38c
int nwRegistry::Start()
{
    OpenRegistry();
    return 0;
}

// 0x350f3c: saved when modified; the keys and their streams are deleted
int nwRegistry::Stop()
{
    if (m_bModified) {
        SaveRegistry();
    }
    int count = m_Keys.m_nCount;
    for (int i = 0; i < count; i++) {
        nwRegistryKey *key = m_Keys[i];
        if (key->m_pStream != nullptr) {
            delete key->m_pStream;
            key->m_pStream = nullptr;
        }
        delete key;
    }
    m_Keys.Clear();
    return 0;
}

// 0x36f06c: the keys from the "reg" resource (a count, then each key's name, size and bytes), and the file name
// to save to
void nwRegistry::OpenRegistry()
{
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (ResourceManager::m_pKernelModuleInst == nullptr) {
        return;
    }
    m_Keys.Clear();
    System::IO::FileType_t type = (System::IO::FileType_t)0;
    System::IO::FileDescriptor file("reg", type);
    System::Resources::ResourceItem *item = resources->GetResource(file);
    if (item != nullptr && item->m_pData != nullptr && item->m_pData->m_nDataSize != 0) {
        MemStream stream(item->m_pData->m_pData, (unsigned long long)item->m_pData->m_nDataSize);
        stream.Open(Stream::OPEN_READ);
        int count = stream.ReadInt32();
        for (int i = 0; i < count; i++) {
            nwRegistryKey *key = new nwRegistryKey();
            char name[256];
            stream.ReadString(name);
            *(String *)key = String(name);
            int size = stream.ReadInt32();
            unsigned char *bytes = new unsigned char[size];
            stream.ReadBuffer(bytes, size);
            MemStream *data = new MemStream();
            key->m_pStream = data;
            data->Open(Stream::OPEN_WRITE);
            key->m_pStream->WriteBuffer(bytes, size);
            delete[] bytes;
            key->m_pStream->Close();
            m_Keys.Add(key);
        }
    }
    m_sFileName = resources->GetFileSystem()->GetDownloadPath();
    System::IO::Paths::NormalizePath(m_sFileName);
    m_sFileName = m_sFileName + String("reg");
}

// 0x327a48: the keys written to the file as OpenRegistry reads them
void nwRegistry::SaveRegistry()
{
    DiskFileStream file(m_sFileName.c_str());
    if (file.Open(Stream::OPEN_WRITE)) {
        int count = m_Keys.m_nCount;
        file.WriteInt32(count);
        for (int i = 0; i < count; i++) {
            file.WriteString(m_Keys[i]->c_str());
            m_Keys[i]->m_pStream->Close();
            m_Keys[i]->m_pStream->Open(Stream::OPEN_READ);
            int size = m_Keys[i]->m_pStream->Size();
            file.WriteInt32(size);
            unsigned char *bytes = new unsigned char[size];
            m_Keys[i]->m_pStream->ReadBuffer(bytes, size);
            file.WriteBuffer(bytes, size);
            delete[] bytes;
            m_Keys[i]->m_pStream->Close();
        }
        file.Close();
        m_bModified = false;
    }
}

// 0x2eba60: the key's stream opened for reading, or null (names compared without case)
Stream *nwRegistry::ReadKey(const char *name)
{
    for (int i = 0; i < m_Keys.m_nCount; i++) {
        if (m_Keys[i]->EqualsNC(name)) {
            m_Keys[i]->m_pStream->Open(Stream::OPEN_READ);
            return m_Keys[i]->m_pStream;
        }
    }
    return nullptr;
}

// 0x351158: the key's stream opened for writing from its start, or a new key's
Stream *nwRegistry::WriteKey(const char *name)
{
    m_bModified = true;
    for (int i = 0; i < m_Keys.m_nCount; i++) {
        if (m_Keys[i]->EqualsNC(name)) {
            m_Keys[i]->m_pStream->Open(Stream::OPEN_READWRITE);
            m_Keys[i]->m_pStream->Seek(Stream::SEEK_POS_BEGIN, 0);
            return m_Keys[i]->m_pStream;
        }
    }
    nwRegistryKey *key = new nwRegistryKey();
    *(String *)key = name;
    key->m_pStream = new MemStream();
    m_Keys.Add(key);
    key->m_pStream->Open(Stream::OPEN_WRITE);
    return key->m_pStream;
}

// 0x350fc4: the first key of the name is taken out of the list and deleted
void nwRegistry::DeleteKey(const char *name)
{
    int found = -1;
    for (int i = 0; i < m_Keys.m_nCount; i++) {
        if (m_Keys[i]->EqualsNC(name)) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        return;
    }
    nwRegistryKey *key = m_Keys[found];
    m_bModified = true;
    int count = m_Keys.m_nCount;
    int at = 0;
    while (at < count && m_Keys[at] != key) {
        at++;
    }
    if (at < count) {
        int removed = count - at;
        if (at + 1 < count) {
            removed = 1;
        }
        for (int i = at + removed; i < m_Keys.m_nCount; i++) {
            m_Keys[i - removed] = m_Keys[i];
        }
        m_Keys.Resize((unsigned int)(m_Keys.m_nCount - removed));
    }
    if (key != nullptr) {
        delete key;
    }
}

// 0x338210: a copy of the list
Array<nwRegistryKey *> nwRegistry::GetAllKeys()
{
    return Array<nwRegistryKey *>(m_Keys);
}

// 0x351350: a key read (mode 0) or written (mode 2); none without a registry or in another mode
Stream *RegistryUIHelper::OpenKey(const char *name, Stream::OpenMode mode)
{
    if (nwRegistry::m_pKernelModuleInst != nullptr) {
        if (mode == Stream::OPEN_READ) {
            return nwRegistry::m_pKernelModuleInst->ReadKey(name);
        }
        if (mode == Stream::OPEN_WRITE) {
            return nwRegistry::m_pKernelModuleInst->WriteKey(name);
        }
    }
    return nullptr;
}

// 0x351388: the widget's position and size
void RegistryUIHelper::ReadWidgetLayout(const char *name, Grin::Widget *widget)
{
    if (widget == nullptr) {
        return;
    }
    Stream *stream = OpenKey(name, Stream::OPEN_READ);
    if (stream == nullptr) {
        return;
    }
    int x = stream->ReadInt32();
    int y = stream->ReadInt32();
    int width = stream->ReadInt32();
    int height = stream->ReadInt32();
    stream->Close();
    widget->SetLayout(x, y, width, height);
}

// 0x351428
void RegistryUIHelper::WriteWidgetLayout(const char *name, Grin::Widget *widget)
{
    if (widget == nullptr) {
        return;
    }
    Stream *stream = OpenKey(name, Stream::OPEN_WRITE);
    if (stream == nullptr) {
        return;
    }
    nwRectT<int> layout = widget->GetLayout(nullptr);
    stream->WriteInt32(layout.left);
    stream->WriteInt32(layout.top);
    stream->WriteInt32(layout.right - layout.left);
    stream->WriteInt32(layout.bottom - layout.top);
    stream->Close();
}

// 0x351588: "" without the key
String RegistryUIHelper::ReadString(const char *name)
{
    Stream *stream = OpenKey(name, Stream::OPEN_READ);
    const char *text;
    char buffer[512];
    if (stream == nullptr) {
        text = "";
    } else {
        text = buffer;
        stream->ReadString(buffer);
        stream->Close();
    }
    return String(text);
}

// 0x35162c
void RegistryUIHelper::WriteString(const char *name, const char *value)
{
    Stream *stream = OpenKey(name, Stream::OPEN_WRITE);
    if (stream != nullptr) {
        stream->WriteString(value);
        stream->Close();
    }
}

// 0x351674: -1 without the key
int RegistryUIHelper::ReadInt32(const char *name)
{
    int value = -1;
    Stream *stream = OpenKey(name, Stream::OPEN_READ);
    if (stream != nullptr) {
        value = stream->ReadInt32();
        stream->Close();
    }
    return value;
}

// 0x3516c0
void RegistryUIHelper::WriteInt32(const char *name, int value)
{
    Stream *stream = OpenKey(name, Stream::OPEN_WRITE);
    if (stream != nullptr) {
        stream->WriteInt32(value);
        stream->Close();
    }
}

} } }
