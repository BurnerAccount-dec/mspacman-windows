#include "NamcoWorks/System/Importers/DataImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include <cstring>

namespace NamcoWorks { namespace System { namespace Importers {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Streams::Stream;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;
using Resources::ResourceData;

ClassDesc *DataImporter::CD;
ClassDesc *RawImporter::CD;
ClassDesc *TextImporter::CD;
ClassDesc *TextResource::CD;

// ---------------------------------------------------------------- DataImporter

// 0x35cb04
DataImporter::DataImporter()
{
}

// 0x35edc0
DataImporter::~DataImporter()
{
}

// 0x2b3058
ClassDesc *DataImporter::GetCD()
{
    return CD;
}

// 0x36115c
bool DataImporter::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358520
bool DataImporter::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x329560
String DataImporter::GetDescription()
{
    return String("DataImporter");
}

// 0x2b829c
void DataImporter::SetProperties(const int &, const int &)
{
}

// 0x2b8294
bool DataImporter::Export(Stream *, ResourceData *)
{
    return false;
}

// ---------------------------------------------------------------- RawImporter

// 0x35ee5c
RawImporter::~RawImporter()
{
}

// 0x35cbf0
void *RawImporter::InstantiateClass()
{
    return new RawImporter();
}

// 0x2b30a8
ClassDesc *RawImporter::GetCD()
{
    return CD;
}

// 0x360d60
bool RawImporter::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358298
bool RawImporter::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32a178
String RawImporter::GetDescription()
{
    return String("RawImporter");
}

// 0x2b845c
bool RawImporter::CanHandleType(const int &type)
{
    return type == 7 || type == 0;
}

// 0x3854ac: the bytes go to the data's buffer, replacing what it held
bool RawImporter::Import(Stream *stream, ResourceData **data, const IO::FileDescriptor &)
{
    if (stream == nullptr)
        return false;
    if (*data == nullptr)
        *data = new ResourceData();
    bool opened = stream->Open(Stream::OPEN_READ);
    if (!opened)
        return false;
    (*data)->m_nDataSize = (long long)stream->Size();
    if ((*data)->m_pData != nullptr) {
        delete[] (*data)->m_pData;  // the game freed the new[] buffer with operator delete
        (*data)->m_pData = nullptr;
    }
    (*data)->m_pData = new unsigned char[(size_t)(*data)->m_nDataSize];
    stream->ReadBuffer((*data)->m_pData, (int)(*data)->m_nDataSize);
    stream->Close();
    return opened;
}

// ---------------------------------------------------------------- TextImporter

// 0x35edf4
TextImporter::~TextImporter()
{
}

// 0x35cd70
void *TextImporter::InstantiateClass()
{
    return new TextImporter();
}

// 0x2b6e3c
ClassDesc *TextImporter::GetCD()
{
    return CD;
}

// 0x360ce8
bool TextImporter::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358208
bool TextImporter::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b8488
bool TextImporter::CanHandleType(const int &type)
{
    return type == 10;
}

// 0x385f48
bool TextImporter::Import(Stream *stream, ResourceData **data, const IO::FileDescriptor &)
{
    if (stream == nullptr)
        return false;
    if (*data == nullptr)
        *data = new TextResource();
    ResourceData *text = *data;
    bool opened = stream->Open(Stream::OPEN_READ);
    if (!opened)
        return false;
    text->MarkAsChanged();
    ((TextResource *)text)->Load(stream);
    stream->Close();
    return opened;
}

// ---------------------------------------------------------------- TextResource

// 0x385f10
TextResource::TextResource()
{
    m_pText = nullptr;
    m_nSize = 0;
    m_nPos = 0;
}

// 0x35f558
TextResource::~TextResource()
{
    if (m_pText != nullptr) {
        delete[] m_pText;   // the game freed the new[] buffer with operator delete
        m_pText = nullptr;
    }
}

// 0x385ffc
void *TextResource::InstantiateClass()
{
    return new TextResource();
}

// 0x2b6e2c
ClassDesc *TextResource::GetCD()
{
    return CD;
}

// 0x360cac
bool TextResource::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358058
bool TextResource::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b94b4: the whole stream, not 0-terminated
void TextResource::Load(Stream *stream)
{
    m_nSize = stream->Size();
    m_nPos = 0;
    if (m_pText != nullptr) {
        delete[] m_pText;
        m_pText = nullptr;
    }
    m_pText = new char[m_nSize];
    stream->ReadBuffer(m_pText, m_nSize);
}

// 0x2fdf4c
void TextResource::Rewind()
{
    m_nPos = 0;
}

// 0x2fdf54
bool TextResource::IsFinished()
{
    return m_nSize <= m_nPos;
}

// 0x32aa8c: the characters up to the next separator, then skips the separators after it. A 0 byte counts as a
// separator (strchr finds the separators' end).
String TextResource::ReadText(char *separators)
{
    if (IsFinished())
        return String("");
    char *text = m_pText;
    int start = m_nPos;
    int size = m_nSize;
    unsigned int length = 0;
    while (m_nPos < size && strchr(separators, (unsigned char)text[m_nPos]) == nullptr) {
        m_nPos++;
        length++;
    }
    while (m_nPos < size && strchr(separators, (unsigned char)text[m_nPos]) != nullptr)
        m_nPos++;
    return String(text + start, length);
}

// 0x32ab64: up to the next "\n"; a "\r" before it stays in the line
String TextResource::ReadLine()
{
    return ReadText((char *)"\n");
}

} } }
