#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"
#include "NamcoWorksApi/Time/HighResTimer.h"
#include "Platform/Log.h"

namespace NamcoWorks { namespace System { namespace Resources {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Streams::Stream;
using NamcoWorksApi::Streams::MemStream;
using NamcoWorksApi::Threads::KrnThreadManager;
using NamcoWorksApi::Time::HighResTimer;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;
using Kernel::Root;
using IO::FileDescriptor;

ClassDesc *ResourceManagerEvent::CD;
ClassDesc *ResourceManager::CD;
ResourceManager *ResourceManager::m_pKernelModuleInst;

// ---------------------------------------------------------------- ResourceManagerEvent

// 0x35a944
ResourceManagerEvent::ResourceManagerEvent()
{
    m_iType = 0;
}

// 0x35aec4: the item is the event's first parameter; there is no sender
ResourceManagerEvent::ResourceManagerEvent(void *item, int type) : Events::GenericEvent(nullptr, item)
{
    m_iType = type;
}

// 0x35ecec
ResourceManagerEvent::~ResourceManagerEvent()
{
}

// 0x35a974
void *ResourceManagerEvent::InstantiateClass()
{
    return new ResourceManagerEvent();
}

// 0x2b3038
ClassDesc *ResourceManagerEvent::GetCD()
{
    return CD;
}

// 0x357b0c
bool ResourceManagerEvent::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357ac4
bool ResourceManagerEvent::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// ---------------------------------------------------------------- ResourceManager

static void Broadcast(void *item, int type)
{
    if (Root::Events() != nullptr)
        Root::Events()->BroadcastEvent(new ResourceManagerEvent(item, type));
}

// 0x434104: becomes the instance before Init sets up the search paths and reads header.bin
ResourceManager::ResourceManager()
{
    m_pKernelModuleInst = this;
    Init();
    m_bUnloading = false;
    m_nFramesSinceResume = 0;
}

// 0x433d80: unloads everything
ResourceManager::~ResourceManager()
{
    int all = -1;
    UnloadResources(all);
    m_pKernelModuleInst = nullptr;
}

// 0x43420c
void *ResourceManager::InstantiateClass()
{
    return new ResourceManager();
}

// 0x2b3048
ClassDesc *ResourceManager::GetCD()
{
    return CD;
}

// 0x360874
bool ResourceManager::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358e68
bool ResourceManager::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32a7c8
String ResourceManager::GetDescription()
{
    return String("Resource Manager");
}

// 0x2b8efc
int ResourceManager::Start()
{
    return 0;
}

// 0x2b8f04
int ResourceManager::Stop()
{
    return 0;
}

// 0x36ad48: suspend and resume signals go to every resource; the unload queue is emptied from the sixth frame after a
// resume on
int ResourceManager::OnTick(long long)
{
    if (m_nFramesSinceResume < 6)
        m_nFramesSinceResume++;
    Events::GenericEvent *signal = Root::Events()->GetFirstEvent(Kernel::KernelSignal::CD);
    if (signal != nullptr) {
        if (((Kernel::KernelSignal *)signal)->m_iSignal == 1) {
            OnSuspendedApplication();
            return 0;
        }
        if (((Kernel::KernelSignal *)signal)->m_iSignal == 2) {
            OnResumedApplication();
            m_nFramesSinceResume = 0;
            return 0;
        }
    }
    if (!m_bUnloading && 5 < m_nFramesSinceResume)
        UnloadResourceArray();
    return 0;
}

// 0x434078
void ResourceManager::Init()
{
    m_FileSystem.SetupFolders();
    LoadResourceInfo(String("header.bin"));
}

// 0x433da0: a count, then for each resource its name, type and qualities, each quality with its typed int properties
void ResourceManager::LoadResourceInfo(const String &fileName)
{
    ResourceManager *manager = m_pKernelModuleInst;
    if (manager == nullptr)
        return;
    FileDescriptor file(fileName, (IO::FileType_t)0);
    ResourceItem *item = manager->GetResource(file);
    if (item == nullptr) {
        _nwKrnOutPrintfI("LoadResourceInfo: File \"%s\" not found", fileName.c_str());
        return;
    }
    MemStream stream(item->m_pData->m_pData, (unsigned long long)item->m_pData->m_nDataSize);
    stream.Open(Stream::OPEN_READ);
    unsigned int count = (unsigned int)stream.ReadInt32();
    if ((unsigned long long)m_ResourceInfos.m_Items.size() < (unsigned long long)count)
        m_ResourceInfos.m_Items.resize((size_t)count, ResourceInfo());
    m_ResourceInfos.m_nCount = (int)count;
    for (int i = 0; i < (int)count; i++) {
        char name[256];
        stream.ReadString(name);
        ResourceInfo &info = m_ResourceInfos[i];
        info.SetResourceName(name);
        info.SetResourceType(stream.ReadInt32());
        int qualities = stream.ReadInt32();
        info.SetQualitiesCount(qualities);
        for (int q = 0; q < qualities; q++) {
            info.SetQuality(q, stream.ReadInt32());
            int properties = stream.ReadInt32();
            info.SetPropertiesCount(q, properties);
            for (int p = 0; p < properties; p++) {
                info.SetPropertyType(q, p, stream.ReadInt32());
                info.SetPropertyValue(q, p, stream.ReadInt32());
            }
        }
    }
    stream.Close();
}

// 0x3233a4: the first resource whose name is part of the file name given; null when none is or it lacks the value
void *ResourceManager::GetResourceProperty(const String &fileName, int quality, int type)
{
    for (int i = 0; i < m_ResourceInfos.m_nCount; i++) {
        if (fileName.Contains(m_ResourceInfos[i].GetResourceFileName().c_str()))
            return m_ResourceInfos[i].GetPropertyValue(quality, type);
    }
    return nullptr;
}

// 0x30eaf0
IO::FileSystem *ResourceManager::GetFileSystem()
{
    return &m_FileSystem;
}

// 0x30eb18
NamcoWorksApi::Types::Array<ResourceItem *> &ResourceManager::GetLoadedResources()
{
    return m_LoadedResources;
}

// 0x331514: the thread manager's "ResmanagerMutex"
void ResourceManager::Lock()
{
    KrnThreadManager::KernelModuleInstance()->EnterCriticalSection(String("ResmanagerMutex"));
}

// 0x331d10
void ResourceManager::Unlock()
{
    KrnThreadManager::KernelModuleInstance()->LeaveCriticalSection(String("ResmanagerMutex"));
}

// 0x36b208: loaded first when it is not in memory yet
ResourceItem *ResourceManager::GetResource(FileDescriptor &file)
{
    ResourceItem *item = GetLoadedResource(file);
    if (item != nullptr)
        return item;
    LoadResource(file, true);
    return GetLoadedResource(file);
}

// 0x31ea04: a loaded resource with the same folder and name, unless it is waiting to be unloaded
ResourceItem *ResourceManager::GetLoadedResource(FileDescriptor &file)
{
    for (int i = 0; i < m_LoadedResources.m_nCount; i++) {
        ResourceItem *item = m_LoadedResources[i];
        if (item != nullptr && item->m_FileDescriptor.SameAs(file)) {
            if (m_UnloadQueue.Contains(item))
                return nullptr;
            return item;
        }
    }
    return nullptr;
}

// 0x30eb20: loaded, or waiting to be unloaded
bool ResourceManager::ResourceExistsInMemory(const FileDescriptor &file)
{
    for (int i = 0; i < m_LoadedResources.m_nCount; i++) {
        ResourceItem *item = m_LoadedResources[i];
        if (item != nullptr && item->m_FileDescriptor.SameAs(file))
            return true;
    }
    for (int i = 0; i < m_UnloadQueue.m_nCount; i++) {
        ResourceItem *item = m_UnloadQueue[i];
        if (item != nullptr && item->m_FileDescriptor.SameAs(file))
            return true;
    }
    return false;
}

// 0x36af90: a new item imports the file; it is kept when an importer made data of it. For a web address the file is
// looked for by its name alone first (there is no downloader). The failure messages are only written for a file with
// no name.
void ResourceManager::LoadResource(FileDescriptor &file, bool onDisk)
{
    if (GetLoadedResource(file) != nullptr)
        return;
    HighResTimer::GetClockValue(false);
    Lock();
    if (IsWebLocation(file)) {
        String name = IO::Paths::GetFilename(file.m_sFileName);
        FileDescriptor local(name, (IO::FileType_t)file.m_eType);
        if (GetResource(local) == nullptr) {
            WebDownloader(file);
            if (GetLoadedResource(file) != nullptr) {
                Unlock();
                return;
            }
        } else {
            file.m_sLocation = local.m_sLocation;
        }
    }
    ResourceItem *item = new ResourceItem();
    item->Import(file, onDisk);
    if (item->m_pData == nullptr) {
        if (file.m_sFileName.Length() == 0) {
            _nwKrnOutPrintfI("Failed to load [%s].\n", file.m_sFileName.c_str());
            if (file.m_sSearchPath.Length() == 0)
                _nwKrnOutPrintfI("File found in location : [%s] but could not be imported.\n", file.m_sLocation.c_str());
        }
        delete item;
        Unlock();
        return;
    }
    m_LoadedResources.Add(item);
    Broadcast(item, 1);
    item->m_nLoadCount++;
    Unlock();
    HighResTimer::GetClockValue(false);
}

// 0x3703b4: queued for deletion; the "being unloaded" event only goes out for an item that may not be unloaded
void ResourceManager::UnloadResource(ResourceItem *item)
{
    if (!m_LoadedResources.Contains(item))
        return;
    if (!item->m_bUnloadable)
        Broadcast(item, 2);
    if (!m_UnloadQueue.Contains(item))
        m_UnloadQueue.Add(item);
}

// 0x370708
void ResourceManager::UnloadResource(FileDescriptor &file)
{
    ResourceItem *item = GetLoadedResource(file);
    if (item != nullptr)
        UnloadResource(item);
}

// 0x36ae44: the resources made while a process was running (all of them for a negative process): queued, announced,
// the queue emptied, then each one still listed is deleted. The deleted items stay in the list of loaded resources.
void ResourceManager::UnloadResources(const int &ownerProcess)
{
    m_bUnloading = true;
    for (int i = 0; i < m_LoadedResources.m_nCount; i++) {
        ResourceItem *item = m_LoadedResources[i];
        if (ownerProcess < 0 || (int)item->GetOwnerProcess() == ownerProcess) {
            m_UnloadQueue.Add(item);
            Broadcast(item, 2);
        }
    }
    UnloadResourceArray();
    for (int i = 0; i < m_LoadedResources.m_nCount; i++) {
        ResourceItem *item = m_LoadedResources[i];
        if (ownerProcess < 0) {
            if (item != nullptr)
                delete item;
        } else if ((int)item->GetOwnerProcess() == ownerProcess) {
            delete item;
        }
    }
    m_bUnloading = false;
}

// 0x36acb8: deletes the queued items that may be unloaded; the others stay queued
void ResourceManager::UnloadResourceArray()
{
    int i = 0;
    while (i < m_UnloadQueue.m_nCount) {
        ResourceItem *item = m_UnloadQueue[i];
        if (!item->m_bUnloadable) {
            i++;
        } else {
            m_LoadedResources.Remove(item);
            m_UnloadQueue.Remove(item);
            if (item != nullptr)
                delete item;
        }
    }
}

// 0x32f82c: the name or folder starts with "http"
bool ResourceManager::IsWebLocation(FileDescriptor &file)
{
    String name(file.m_sFileName);
    name.ToLowerCase();
    String location(file.m_sLocation);
    location.ToLowerCase();
    if (name.Find("http") == 0)
        return true;
    return location.Find("http") == 0;
}

// 0x30eaec: empty in the game
void ResourceManager::WebDownloader(FileDescriptor &)
{
}

// 0x30eb14: empty in the game
void ResourceManager::ReloadChangedFiles()
{
}

// 0x30eb10: empty in the game
void ResourceManager::ExportResourceSchemeToHeaderFile(FileDescriptor &)
{
}

// 0x35af0c
void ResourceManager::OnRendererContextDestroy()
{
    for (int i = 0; i < m_LoadedResources.m_nCount; i++)
        Broadcast(m_LoadedResources[i], 6);
}

// 0x35af9c
void ResourceManager::OnSuspendedApplication()
{
    for (int i = 0; i < m_LoadedResources.m_nCount; i++)
        Broadcast(m_LoadedResources[i], 4);
}

// 0x35b02c: not for the items waiting to be unloaded
void ResourceManager::OnResumedApplication()
{
    for (int i = 0; i < m_LoadedResources.m_nCount; i++) {
        ResourceItem *item = m_LoadedResources[i];
        bool queued = false;
        for (int j = 0; j < m_UnloadQueue.m_nCount; j++) {
            if (item == m_UnloadQueue[j])
                queued = true;
        }
        if (!queued)
            Broadcast(item, 5);
    }
}

} } }
