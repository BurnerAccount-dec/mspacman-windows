// NamcoWorks::System::Resources::ResourceItem (0x120 bytes): a loaded file and the data an importer made of it
#pragma once
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorksApi/Types/Array.h"

namespace NamcoWorksApi { namespace Streams { class Stream; } }

namespace NamcoWorks { namespace System { namespace Resources {

class ResourceData;

class ResourceItem : public Reflection::nwObject
{
public:
    IO::FileDescriptor m_FileDescriptor;                    // 0x10
    ResourceData *m_pData;                                  // 0xe0: null when no importer took the file
    int m_nLoadCount;                                       // 0xe8
    bool m_bUnloadable;                                     // 0xec: the resource manager may delete it
    NamcoWorksApi::Types::Array<IO::FileDescriptor> m_Configurations;  // 0xf0: files to choose from

    static Reflection::ClassDesc *CD;

    ResourceItem();
    ~ResourceItem() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    virtual void Import(IO::FileDescriptor &file, bool onDisk);
    virtual void Import(NamcoWorksApi::Streams::Stream *stream);
    virtual void Import(NamcoWorksApi::Types::Array<IO::FileDescriptor> &files);
    virtual void Export(IO::FileDescriptor &file);
    virtual void ImportAgain();

    void ChooseByConfiguration();
};

} } }
