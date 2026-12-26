// NamcoWorks::System::Resources::ResourceManager: the kernel module that loads files through importers and keeps them
#pragma once
#include "NamcoWorks/System/Events/EventDispatcher.h"
#include "NamcoWorks/System/IO/FileSystem.h"
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorks/System/Resources/ResourceInfo.h"
#include "NamcoWorksApi/Types/Array.h"

namespace NamcoWorks { namespace System { namespace Resources {

class ResourceItem;

// Broadcast about a resource: 1 loaded, 2 being unloaded, 4 application suspended, 5 resumed, 6 renderer context lost
class ResourceManagerEvent : public Events::GenericEvent
{
public:
    int m_iType;    // 0x3c

    static Reflection::ClassDesc *CD;

    ResourceManagerEvent();
    ResourceManagerEvent(void *item, int type);
    ~ResourceManagerEvent() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
};

class ResourceManager : public Kernel::KernelModule
{
public:
    NamcoWorksApi::Types::Array<ResourceInfo> m_ResourceInfos;     // 0x40: from header.bin
    NamcoWorksApi::Types::Array<ResourceItem *> m_LoadedResources; // 0x70
    NamcoWorksApi::Types::Array<ResourceItem *> m_UnloadQueue;     // 0xa0: deleted in a later frame
    bool m_bUnloading;                                              // 0xd0
    int m_nFramesSinceResume;                                       // 0xd4: counts to 6; the queue waits until then
    IO::FileSystem m_FileSystem;                                    // 0xd8

    static Reflection::ClassDesc *CD;
    static ResourceManager *m_pKernelModuleInst;

    ResourceManager();
    ~ResourceManager() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    int Start() override;
    int Stop() override;
    int OnTick(long long ticks) override;

    void Init();
    void LoadResourceInfo(const NamcoWorksApi::Types::String &fileName);
    void *GetResourceProperty(const NamcoWorksApi::Types::String &fileName, int quality, int type);
    IO::FileSystem *GetFileSystem();
    NamcoWorksApi::Types::Array<ResourceItem *> &GetLoadedResources();
    static void Lock();
    static void Unlock();

    ResourceItem *GetResource(IO::FileDescriptor &file);
    ResourceItem *GetLoadedResource(IO::FileDescriptor &file);
    bool ResourceExistsInMemory(const IO::FileDescriptor &file);
    void LoadResource(IO::FileDescriptor &file, bool onDisk);
    void UnloadResource(ResourceItem *item);
    void UnloadResource(IO::FileDescriptor &file);
    void UnloadResources(const int &ownerProcess);
    void UnloadResourceArray();
    bool IsWebLocation(IO::FileDescriptor &file);
    void WebDownloader(IO::FileDescriptor &file);
    void ReloadChangedFiles();
    void ExportResourceSchemeToHeaderFile(IO::FileDescriptor &file);

    void OnRendererContextDestroy();
    void OnSuspendedApplication();
    void OnResumedApplication();
};

} } }
