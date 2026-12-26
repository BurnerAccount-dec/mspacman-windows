// NamcoWorksApi::Threads, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
// The game used pthreads: recursive mutexes and detached threads. Here std::recursive_mutex and a detached std::thread.
#include "NamcoWorksApi/Threads/KrnThreadManager.h"
#include <cstdio>
#include <functional>
#include <thread>

namespace NamcoWorksApi { namespace Threads {

using Types::String;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;

KrnThreadManager *KrnThreadManager::m_pKernelModuleInst;
ClassDesc *KrnThreadManager::CD;

// ---------------------------------------------------------------- Mutex

// 0x331198
Mutex::Mutex(String name)
{
    m_pCount = 0;
    m_pNext = nullptr;
    m_sName = name;
}

// 0x32b200
Mutex::~Mutex()
{
    m_sName = (const char *)nullptr;
}

// 0x2d6db8
int Mutex::LockMutex()
{
    m_Mutex.lock();
    m_pCount = m_pCount + 1;
    return 0;
}

// the count going below 0 is reported and reset
// 0x2d6de0
int Mutex::UnlockMutex()
{
    int count = m_pCount;
    m_pCount = count - 1;
    if (count - 1 < 0) {
        printf("m_pCount  < 0 !!!!");
        m_pCount = 0;
    }
    m_Mutex.unlock();
    return 0;
}

// ---------------------------------------------------------------- MutexArray

// 0x2d6e1c
MutexArray::MutexArray()
{
    m_pFirst = nullptr;
}

// 0x32b250
MutexArray::~MutexArray()
{
    Mutex *mutex;
    while ((mutex = m_pFirst) != nullptr) {
        m_pFirst = mutex->m_pNext;
        delete mutex;
    }
}

// new mutexes go at the front; false when one of that name exists
// 0x331268
bool MutexArray::AddMutex(String name)
{
    for (Mutex *mutex = m_pFirst; mutex != nullptr; mutex = mutex->m_pNext) {
        if (mutex->m_sName == name)
            return false;
    }
    Mutex *mutex = new Mutex(String(name));
    mutex->m_pNext = m_pFirst;
    m_pFirst = mutex;
    return true;
}

// 0x317c4c
bool MutexArray::HasMutex(String name)
{
    for (Mutex *mutex = m_pFirst; mutex != nullptr; mutex = mutex->m_pNext) {
        if (mutex->m_sName == name)
            return true;
    }
    return false;
}

// 0x317c04
Mutex *MutexArray::GetMutex(String name)
{
    Mutex *mutex = m_pFirst;
    while (mutex != nullptr && !(mutex->m_sName == name))
        mutex = mutex->m_pNext;
    return mutex;
}

// ---------------------------------------------------------------- _nwKrnThread

// 0x2d6e60
_nwKrnThread::_nwKrnThread(void (*function)(void *), void *argument)
{
    m_pfnFunction = function;
    m_iThreadID = 0;
    m_pArgument = argument;
    m_bRunning = true;
    m_iProgress = 0;
}

// 0x2d6e7c
_nwKrnThread::~_nwKrnThread()
{
}

// runs the operation, then marks it ended at 100%
// 0x2d6e24
void *_nwKrnThread::LongOperationFunc(void *thread)
{
    _nwKrnThread *operation = (_nwKrnThread *)thread;
    operation->m_pfnFunction(operation->m_pArgument);
    operation->m_bRunning = false;
    operation->m_iProgress = 100;
    return nullptr;
}

// 0x2d6e58
void *_nwKrnThread::wrapper(void *thread)
{
    LongOperationFunc(thread);
    return nullptr;
}

// 0x2d6e80
bool _nwKrnThread::LongOperationEnded()
{
    return !m_bRunning;
}

// 0x2d6e8c
void _nwKrnThread::SetLongOperationProgress(int progress)
{
    m_iProgress = progress;
}

// 0x2d6e94
int _nwKrnThread::GetLongOperationProgress()
{
    return m_iProgress;
}

// 0x2d6e9c
void _nwKrnThread::SetThreadID(long long id)
{
    m_iThreadID = id;
}

// ---------------------------------------------------------------- KrnThreadManager

// 0x364e64
KrnThreadManager::KrnThreadManager()
{
    m_pMutexes = nullptr;
    m_pThreads = nullptr;
    m_pKernelModuleInst = this;
    m_pThreads = new _nwKrnThread *[20];
    for (long i = 0; i < 20; i++)
        m_pThreads[i] = nullptr;
}

KrnThreadManager::~KrnThreadManager()
{
    MutexArray *mutexes = m_pMutexes;
    if (mutexes != nullptr) {
        delete mutexes;
        m_pMutexes = nullptr;
    }
    if (m_pThreads != nullptr) {
        for (long i = 0; i < 20; i++) {
            if (m_pThreads[i] != nullptr) {
                delete m_pThreads[i];
                m_pThreads[i] = nullptr;
            }
        }
        delete[] m_pThreads;
        m_pThreads = nullptr;
    }
    m_pKernelModuleInst = nullptr;
}

// 0x364ee8
void *KrnThreadManager::InstantiateClass()
{
    return new KrnThreadManager();
}

// 0x2d6eb0
KrnThreadManager *KrnThreadManager::KernelModuleInstance()
{
    return m_pKernelModuleInst;
}

// 0x2b4d5c
ClassDesc *KrnThreadManager::GetCD()
{
    return CD;
}

// 0x357c80
bool KrnThreadManager::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357cbc
bool KrnThreadManager::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b4d54
int KrnThreadManager::Stop()
{
    return 0;
}

// 0x33134c
bool KrnThreadManager::AddMutex(const String &name)
{
    if (m_pMutexes == nullptr)
        m_pMutexes = new MutexArray();
    return m_pMutexes->AddMutex(String(name));
}

// a mutex is made the first time its name is used
// 0x331414
void KrnThreadManager::LockMutex(const String &name)
{
    if (m_pMutexes == nullptr) {
        AddMutex(name);
        LockMutex(name);
        return;
    }
    if (!m_pMutexes->HasMutex(String(name)))
        AddMutex(name);
    m_pMutexes->GetMutex(String(name))->LockMutex();
}

// 0x3315a4
void KrnThreadManager::UnlockMutex(const String &name)
{
    if (m_pMutexes == nullptr) {
        AddMutex(name);
        UnlockMutex(name);
        return;
    }
    if (!m_pMutexes->HasMutex(String(name)))
        AddMutex(name);
    m_pMutexes->GetMutex(String(name))->UnlockMutex();
}

// 0x331510
void KrnThreadManager::EnterCriticalSection(const String &name)
{
    if (m_pMutexes == nullptr) {
        AddMutex(name);
        LockMutex(name);
        return;
    }
    if (!m_pMutexes->HasMutex(String(name)))
        AddMutex(name);
    m_pMutexes->GetMutex(String(name))->LockMutex();
}

// 0x3316a0
void KrnThreadManager::LeaveCriticalSection(const String &name)
{
    if (m_pMutexes == nullptr) {
        AddMutex(name);
        UnlockMutex(name);
        return;
    }
    if (!m_pMutexes->HasMutex(String(name)))
        AddMutex(name);
    m_pMutexes->GetMutex(String(name))->UnlockMutex();
}

// a detached thread, started under "kernMutex"; the last argument is not used. Returns the thread's ID.
// 0x3317c4
long long KrnThreadManager::SpawnThread(void *(*function)(void *), void *argument, int)
{
    EnterCriticalSection(String("kernMutex"));
    std::thread thread(function, argument);
    long long id = (long long)std::hash<std::thread::id>()(thread.get_id());
    thread.detach();
    LeaveCriticalSection(String("kernMutex"));
    return id;
}

// Runs the function on a new thread. Ended operations' slots are freed, then the new one takes the first free slot
// of the 20 (with none free the game writes it at index -1; that is kept).
// 0x3318c8
_nwKrnThread *KrnThreadManager::BeginLongOperation(void (*function)(void *), void *argument)
{
    _nwKrnThread *operation = new _nwKrnThread(function, argument);
    long long id = SpawnThread(_nwKrnThread::wrapper, operation, 0);
    operation->SetThreadID(id);
    for (long i = 0; i < 20; i++) {
        if (m_pThreads[i] != nullptr && m_pThreads[i]->LongOperationEnded())
            ReleaseThread(m_pThreads[i]);
    }
    int slot;
    for (slot = 0; slot < 20; slot++) {
        if (m_pThreads[slot] == nullptr)
            break;
    }
    if (slot == 20)
        slot = -1;
    m_pThreads[slot] = operation;
    return operation;
}

// 0x2d6ec0
void KrnThreadManager::ReleaseThread(_nwKrnThread *&thread)
{
    _nwKrnThread *operation = thread;
    if (operation != nullptr) {
        for (long i = 0; i < 20; i++) {
            if (m_pThreads[i] == operation) {
                delete operation;
                m_pThreads[i] = nullptr;
                break;
            }
        }
        thread = nullptr;
    }
}

// empty in the game
// 0x2d6ea4
void *KrnThreadManager::AllocAutoReleasePool()
{
    return nullptr;
}

// 0x2d6eac
void KrnThreadManager::ReleaseAutoReleasePool(void *)
{
}

} }
