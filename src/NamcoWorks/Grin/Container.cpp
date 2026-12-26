// NamcoWorks::Grin::Container, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Container.h"
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"
#include <string.h>

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Threads::KrnThreadManager;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;

ClassDesc *Container::CD;

// 0x39e080
Container::Container(const char *name) : m_Bits(16)
{
    m_pParent = nullptr;
    m_pOwner = nullptr;
    m_bEnabled = true;
    m_bDestroyed = false;
    m_iOwnerProcess = 0xff;
    m_pUserData = nullptr;
    m_uidName.CreateFrom(name);
    m_Bits.m_nBytes = 8;
    memset(m_Bits.m_Bytes, 0, 8);
}

// 0x39e1b4
void *Container::InstantiateClass()
{
    return new Container("Container");
}

// 0x2b330c
ClassDesc *Container::GetCD()
{
    return CD;
}

// 0x3633cc
bool Container::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3573e0
bool Container::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x39e200: the handlers are told first, then the children and the owned items are deleted
Container::~Container()
{
    m_OnDeleted.DoHandle(this);
    DeleteAllChildren();
    SetParent(nullptr);
    SetOwner(nullptr);
}

// 0x32e45c: the class name
String Container::GetDescription()
{
    return String(GetCD()->m_sName);
}

// 0x2ba7c0
void Container::OnPropertyChanged(nw_property *property)
{
    if (property == &m_bEnabled) {
        OnEnabled();
    }
}

// 0x2db554: the process the item was attached to, else its parent's
unsigned char Container::GetOwnerProcess()
{
    if (m_iOwnerProcess != 0xff) {
        return m_iOwnerProcess;
    }
    if (GetParent() == nullptr) {
        return m_iOwnerProcess;
    }
    return GetParent()->GetOwnerProcess();
}

// 0x2b633c
void Container::OnParentChanged(Container *)
{
}

// 0x2b6348
void Container::OnEnabled()
{
}

// 0x347718: under the "ContainerMutex" lock; an item given a parent loses its owner
void Container::SetParent(Container *parent)
{
    KrnThreadManager *threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr) {
        threads->EnterCriticalSection(String("ContainerMutex"));
    }
    if (parent != nullptr) {
        SetOwner(nullptr);
    }
    Container *oldParent = m_pParent;
    if (oldParent != nullptr) {
        if (oldParent != parent) {
            oldParent->OnItemRemoved(this);
        }
        Container *item = this;
        oldParent->GetChildren().Remove(item);
    }
    m_pParent = parent;
    if (parent != nullptr) {
        Container *item = this;
        parent->m_Children.Add(item);
    }
    if (oldParent != m_pParent) {
        OnParentChanged(oldParent);
    }
    threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr) {
        threads->LeaveCriticalSection(String("ContainerMutex"));
    }
    if (parent != nullptr) {
        parent->OnItemAdded(this);
    }
}

// 0x2b62ec
void Container::OnItemAdded(Container *)
{
}

// 0x2b62f0
void Container::OnItemRemoved(Container *)
{
}

// 0x346bcc: only in the process the item belongs to (or any, for 0xff). Children first, then owned items; each
// destroyed one is taken out of its list and deleted, the others are updated while enabled.
int Container::Update(long long ticks)
{
    unsigned char process = m_iOwnerProcess;
    if (process != 0xff && (unsigned int)process != (unsigned int)System::Kernel::Root::GetCurrentTimesliceProcess()) {
        return 0;
    }
    OnUpdate(ticks);
    for (int i = 0; i < m_Children.m_nCount; i++) {
        Container *child = m_Children[i];
        if (!child->m_bDestroyed) {
            if (child->IsEnabled()) {
                child->Update(ticks);
            }
        } else {
            if (i > -1) {
                m_Children.RemoveAt(i, 1);
            }
            i = i - 1;
            delete child;
        }
    }
    for (int i = 0; i < m_Siblings.m_nCount; i++) {
        Container *item = m_Siblings[i];
        if (!item->m_bDestroyed) {
            if (item->IsEnabled()) {
                item->Update(ticks);
            }
        } else {
            if (i > -1) {
                m_Siblings.RemoveAt(i, 1);
            }
            i = i - 1;
            delete item;
        }
    }
    return 1;
}

// 0x2b62f4
int Container::OnUpdate(long long)
{
    return 1;
}

// 0x2f6394
void Container::Enable(bool enable)
{
    m_bEnabled = enable;
    OnEnabled();
}

// 0x2f63c4
void Container::Disable()
{
    m_bEnabled = false;
    OnEnabled();
}

// 0x2f59a4
bool Container::IsEnabled()
{
    return (bool)m_bEnabled;
}

// 0x2b6340
void Container::OnDebugEnable()
{
}

// 0x2b6344
void Container::OnDebugDisable()
{
}

// 0x2bd1fc: from the last child, then from the last owned item; each deletion takes the item out of the list
void Container::DeleteAllChildren()
{
    for (;;) {
        Container *child;
        do {
            if (m_Children.m_nCount == 0) {
                for (;;) {
                    Container *item;
                    do {
                        if (m_Siblings.m_nCount == 0) {
                            return;
                        }
                        item = m_Siblings[m_Siblings.m_nCount - 1];
                    } while (item == nullptr);
                    delete item;
                }
            }
            child = m_Children[m_Children.m_nCount - 1];
        } while (child == nullptr);
        delete child;
    }
}

// 0x3474e4: this item, then every child's and owned item's tree
void Container::FindChildByClass(ClassDesc *desc, Array<Container *> &found)
{
    if (IsKindOf(desc)) {
        Container *item = this;
        found.Add(item);
    }
    for (int i = 0; i < m_Children.m_nCount; i++) {
        m_Children[i]->FindChildByClass(desc, found);
    }
    for (int i = 0; i < m_Siblings.m_nCount; i++) {
        m_Siblings[i]->FindChildByClass(desc, found);
    }
}

// 0x2db3f4
Array<Container *> &Container::GetChildren()
{
    return m_Children;
}

// 0x2db60c
Array<Container *> &Container::GetSiblings()
{
    return m_Siblings;
}

// 0x2db54c
Container *Container::GetParent()
{
    return m_pParent;
}

// 0x2db5c0
Container *Container::GetOwner()
{
    return m_pOwner;
}

// 0x3475e8: under the "ContainerMutex" lock; an item given an owner loses its parent
void Container::SetOwner(Container *owner)
{
    KrnThreadManager *threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr) {
        threads->EnterCriticalSection(String("ContainerMutex"));
    }
    if (m_pOwner != nullptr) {
        Container *item = this;
        m_pOwner->m_Siblings.Remove(item);
    }
    m_pOwner = owner;
    if (owner != nullptr) {
        SetParent(nullptr);
        Container *item = this;
        m_pOwner->m_Siblings.Add(item);
    }
    threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr) {
        threads->LeaveCriticalSection(String("ContainerMutex"));
    }
}

// 0x2db5a4: deleted by the next update of its parent or owner
void Container::Destroy()
{
    m_bDestroyed = true;
}

// 0x2db5b8
void *Container::GetUserData()
{
    return m_pUserData;
}

// 0x2db5b0
void Container::SetUserData(void *data)
{
    m_pUserData = data;
}

// 0x2db614: swaps the child with the one before it
void Container::MoveChildUp(Container *child)
{
    for (int i = 0; i < m_Children.m_nCount; i++) {
        if (child == m_Children[i] && i > 0) {
            m_Children[i] = m_Children[i - 1];
            m_Children[i - 1] = child;
            return;
        }
    }
}

// 0x2db664: swaps the child with the one after it
void Container::MoveChildDown(Container *child)
{
    for (int i = 0; i < m_Children.m_nCount; i++) {
        if (child == m_Children[i] && i < m_Children.m_nCount - 1) {
            m_Children[i] = m_Children[i + 1];
            m_Children[i + 1] = child;
            return;
        }
    }
}

// 0x2db6bc: false for a null parent
bool Container::HasParent(Container *parent)
{
    Container *item = this;
    do {
        item = item->GetParent();
        if (item == parent) {
            return parent != nullptr;
        }
    } while (item != nullptr);
    return false;
}

// 0x2db6f0
Container *Container::GetParentOfType(ClassDesc *desc)
{
    Container *item = this;
    for (;;) {
        item = item->GetParent();
        if (item == nullptr) {
            return nullptr;
        }
        if (item->IsKindOf(desc)) {
            return item;
        }
    }
}

// 0x316e74: among the children only
Container *Container::GetChildByID(const char *id)
{
    for (int i = 0; i < m_Children.m_nCount; i++) {
        if (m_Children[i]->m_uidName.Equals(id)) {
            return m_Children[i];
        }
    }
    return nullptr;
}

// 0x316ee4: the item, then each child before that child's own children
Container *Container::SearchAllChildren(Container *item, const char *id)
{
    if (item->m_uidName.Equals(id)) {
        return item;
    }
    for (int i = 0; i < item->GetChildren().m_nCount; i++) {
        if (item->GetChildren()[i]->m_uidName.Equals(id)) {
            return item->GetChildren()[i];
        }
        Container *found = SearchAllChildren(item->GetChildren()[i], id);
        if (found != nullptr) {
            return found;
        }
    }
    return nullptr;
}

// 0x316fa8: the same search as SearchAllChildren
Container *Container::FindChildByID(const char *id)
{
    if (m_uidName.Equals(id)) {
        return this;
    }
    for (int i = 0; i < GetChildren().m_nCount; i++) {
        if (GetChildren()[i]->m_uidName.Equals(id)) {
            return GetChildren()[i];
        }
        Container *found = SearchAllChildren(GetChildren()[i], id);
        if (found != nullptr) {
            return found;
        }
    }
    return nullptr;
}

// 0x365cb8: the item belongs to the process from then on, and the process lists it among its interface
void Container::AttachToProcess(void *process)
{
    m_iOwnerProcess = 0xff;
    if (process != nullptr && ((System::Reflection::nwObject *)process)->IsKindOf(System::Kernel::KernelProcess::CD)) {
        int id = System::Kernel::Root::GetProcessID(process);
        if (id > -1) {
            m_iOwnerProcess = (unsigned char)id;
        }
        ((System::Kernel::KernelDaemon *)process)->RegisterUserInterfaceElement(this);
    }
}

} }
