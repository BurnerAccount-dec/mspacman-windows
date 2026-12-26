// NamcoWorks::System::Importers: the importer base class and the importers for raw and text files
#pragma once
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorks/System/Resources/ResourceData.h"

namespace NamcoWorksApi { namespace Streams { class Stream; } }

namespace NamcoWorks { namespace System { namespace Importers {

// Turns a file of the types it handles into ResourceData (abstract)
class DataImporter : public Reflection::nwObject
{
public:
    static Reflection::ClassDesc *CD;

    DataImporter();
    ~DataImporter() override;
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    virtual bool CanHandleType(const int &type) = 0;
    virtual void SetProperties(const int &param1, const int &param2);
    // Makes the data when *data is null, else fills in the one given
    virtual bool Import(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData **data, const IO::FileDescriptor &file) = 0;
    virtual bool Export(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData *data);
};

// Types 0 and 7: the file's bytes as they are
class RawImporter : public DataImporter
{
public:
    static Reflection::ClassDesc *CD;

    ~RawImporter() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    bool CanHandleType(const int &type) override;
    bool Import(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData **data, const IO::FileDescriptor &file) override;
};

// Type 10: a TextResource
class TextImporter : public DataImporter
{
public:
    static Reflection::ClassDesc *CD;

    ~TextImporter() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    bool CanHandleType(const int &type) override;
    bool Import(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData **data, const IO::FileDescriptor &file) override;
};

// A text file read in words or lines (0x160 bytes)
class TextResource : public Resources::ResourceData
{
public:
    int m_nSize;            // 0x150
    int m_nPos;             // 0x154
    char *m_pText;          // 0x158

    static Reflection::ClassDesc *CD;

    TextResource();
    ~TextResource() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    virtual void Load(NamcoWorksApi::Streams::Stream *stream);

    void Rewind();
    bool IsFinished();
    NamcoWorksApi::Types::String ReadText(char *separators);
    NamcoWorksApi::Types::String ReadLine();
};

} } }
