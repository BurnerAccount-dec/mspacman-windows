// NamcoWorksApi::Threads (libfmk.so, arm64): named recursive mutexes, detached threads and "long operations".
#pragma once
#include "NamcoWorksApi/Types/String.h"
#include "NamcoWorks/System/Kernel/Kernel.h"
#include <mutex>

namespace NamcoWorksApi { namespace Threads {

// A recursive mutex (the game made PTHREAD_MUTEX_RECURSIVE ones) with a lock count; Mutexes form a singly linked list
class Mutex
{
public:
    std::recursive_mutex m_Mutex;   // 0x00
    int m_pCount;                   // 0x28
    Types::String m_sName;          // 0x30
    Mutex *m_pNext;                 // 0x60

    Mutex(Types::String name);
    ~Mutex();
    int LockMutex();
    int UnlockMutex();
};

class MutexArray
{
public:
    Mutex *m_pFirst;    // 0x00

    MutexArray();
    ~MutexArray();
    bool AddMutex(Types::String name);
    bool HasMutex(Types::String name);
    Mutex *GetMutex(Types::String name);
};

class _nwKrnThread
{
public:
    long long m_iThreadID;          // 0x00
    void (*m_pfnFunction)(void *);  // 0x08
    void *m_pArgument;              // 0x10
    bool m_bRunning;                // 0x18
    int m_iProgress;                // 0x1c

    _nwKrnThread(void (*function)(void *), void *argument);
    ~_nwKrnThread();
    static void *LongOperationFunc(void *thread);
    static void *wrapper(void *thread);
    bool LongOperationEnded();
    void SetLongOperationProgress(int progress);
    int GetLongOperationProgress();
    void SetThreadID(long long id);
};

class KrnThreadManager : public NamcoWorks::System::Kernel::KernelModule
{
public:
    MutexArray *m_pMutexes;         // 0x40
    _nwKrnThread **m_pThreads;      // 0x48: 20 slots

    static KrnThreadManager *m_pKernelModuleInst;
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    KrnThreadManager();
    ~KrnThreadManager() override;
    static void *InstantiateClass();
    static KrnThreadManager *KernelModuleInstance();

    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int Stop() override;

    bool AddMutex(const Types::String &name);
    void LockMutex(const Types::String &name);
    void UnlockMutex(const Types::String &name);
    void EnterCriticalSection(const Types::String &name);
    void LeaveCriticalSection(const Types::String &name);
    long long SpawnThread(void *(*function)(void *), void *argument, int unused);
    _nwKrnThread *BeginLongOperation(void (*function)(void *), void *argument);
    void ReleaseThread(_nwKrnThread *&thread);
    static void *AllocAutoReleasePool();
    static void ReleaseAutoReleasePool(void *pool);
};

} }
