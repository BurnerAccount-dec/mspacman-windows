#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Importers/DataImporter.h"
#include "NamcoWorks/System/IO/FileSystem.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "Platform/Log.h"

namespace NamcoWorks { namespace System { namespace Resources {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Streams::Stream;
using NamcoWorksApi::Streams::FileStream;
using NamcoWorksApi::Streams::MemStream;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;
using Importers::DataImporter;

ClassDesc *ResourceItem::CD;

// 0x35f83c
ResourceItem::ResourceItem()
{
    m_pData = nullptr;
    m_bUnloadable = true;
    m_nLoadCount = 0;
}

// 0x3d8e3c
ResourceItem::~ResourceItem()
{
    if (m_pData != nullptr) {
        delete m_pData;
        m_pData = nullptr;
    }
    m_Configurations.Clear();
}

// 0x35f8b8
void *ResourceItem::InstantiateClass()
{
    return new ResourceItem();
}

// 0x2b3018
ClassDesc *ResourceItem::GetCD()
{
    return CD;
}

// 0x3608b0
bool ResourceItem::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357d88
bool ResourceItem::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32a798
String ResourceItem::GetDescription()
{
    return String("Resource Item");
}

// 0x3d9438: opens the file through the resource manager's file system and imports it; the caller's descriptor gets
// the search path and storage it was found with
void ResourceItem::Import(IO::FileDescriptor &file, bool onDisk)
{
    m_Configurations.Resize(0);
    if (file.m_eType == IO::FILE_TYPE_UNKNOWN)
        file.AutodetectType();
    m_FileDescriptor = file;
    if (ResourceManager::m_pKernelModuleInst != nullptr) {
        FileStream *stream = ResourceManager::m_pKernelModuleInst->GetFileSystem()->OpenFile(m_FileDescriptor, onDisk);
        if (stream != nullptr) {
            Import(stream);
            delete stream;
            file = m_FileDescriptor;
        }
    }
}

// 0x3602ac: each importer class in registration order, until one that handles the file's type imports it. The file is
// read into memory first; the importer gets it as a memory stream it opens itself.
void ResourceItem::Import(Stream *stream)
{
    if (ResourceManager::m_pKernelModuleInst == nullptr)
        return;
    ResourceManager::Lock();
    Array<ClassDesc *> importers;
    ClassLibrary::Instance()->FindClasses(DataImporter::CD, importers);
    for (int i = 0; i < importers.m_nCount; i++) {
        ClassDesc *desc = importers[i];
        if (desc->m_bAbstract)
            continue;
        if (desc->m_pfnInstantiate == nullptr)
            continue;   // an importer this port does not have yet (the game has them all)
        DataImporter *importer = (DataImporter *)ClassLibrary::Instance()->InvokeConstructor(desc);
        int type = m_FileDescriptor.m_eType;
        bool imported = false;
        if (importer->CanHandleType(type)) {
            String importerName(importer->GetCD()->m_sName);
            importer->SetProperties(m_FileDescriptor.m_nParam1, m_FileDescriptor.m_nParam2);
            int size = stream->Size();
            if (size < 1) {
                imported = false;
            } else {
                unsigned char *buffer = new unsigned char[size];
                stream->Open(Stream::OPEN_READ);
                stream->ReadBuffer(buffer, size);
                stream->Close();
                MemStream memory(buffer, (unsigned long long)size);
                memory.TakeOwnership();
                memory.Close();
                m_pData = nullptr;
                imported = importer->Import(&memory, &m_pData, m_FileDescriptor);
                if (m_pData == nullptr)
                    _nwKrnOutPrintfI("Import data: %s\n", "null");
                if (!imported) {
                    _nwKrnOutPrintfI("Import data: %s\n", "not ok");
                    if (m_pData != nullptr)
                        delete m_pData;
                    m_pData = nullptr;
                } else {
                    m_pData->m_iIdentifier.m_iValue = -1;
                    m_pData->m_sSource.m_sValue = m_FileDescriptor.m_sLocation + m_FileDescriptor.m_sFileName;
                    m_pData->m_FileDescriptor = m_FileDescriptor;
                }
            }
        }
        delete importer;
        if (imported)
            break;
    }
    ResourceManager::Unlock();
}

// 0x368e88: takes the list of files and imports the one ChooseByConfiguration picks
void ResourceItem::Import(Array<IO::FileDescriptor> &files)
{
    m_Configurations.m_Items = files.m_Items;
    m_Configurations.m_nCount = files.m_nCount;
    ChooseByConfiguration();
    Import(m_FileDescriptor, true);
}

// 0x360618: written by the first importer that handles the type and can export it; the file goes to the internal folder
void ResourceItem::Export(IO::FileDescriptor &file)
{
    ResourceManager *manager = ResourceManager::m_pKernelModuleInst;
    if (manager == nullptr)
        return;
    Array<ClassDesc *> importers;
    ClassLibrary::Instance()->FindClasses(DataImporter::CD, importers);
    for (int i = 0; i < importers.m_nCount; i++) {
        ClassDesc *desc = importers[i];
        if (desc->m_bAbstract)
            continue;
        if (desc->m_pfnInstantiate == nullptr)
            continue;   // an importer this port does not have yet (the game has them all)
        DataImporter *importer = (DataImporter *)ClassLibrary::Instance()->InvokeConstructor(desc);
        int type = file.m_eType;
        bool exported = false;
        if (importer->CanHandleType(type)) {
            file.Copy(m_FileDescriptor);
            FileStream *stream = manager->GetFileSystem()->CreateFile(file);
            exported = importer->Export(stream, m_pData);
            if (stream != nullptr)
                delete stream;
            if (exported)
                _nwKrnOutPrintfI("ResManager: resource written to [%s/%s/%s]\n", file.m_sSearchPath.c_str(),
                                 file.m_sLocation.c_str(), file.m_sFileName.c_str());
        }
        delete importer;
        if (exported)
            break;
    }
}

// 0x2b8ecc: imports the data's file again, through the search paths
void ResourceItem::ImportAgain()
{
    if (m_pData != nullptr)
        Import(m_pData->m_FileDescriptor, true);
}

// 0x332eb4: always the first file of the list
void ResourceItem::ChooseByConfiguration()
{
    m_FileDescriptor = m_Configurations[0];
}

} } }
