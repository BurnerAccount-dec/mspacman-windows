// NamcoWorks::Grin::GrinItem and Component, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/GrinItem.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Streams::Stream;
using NamcoWorksApi::Threads::KrnThreadManager;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;
using System::Reflection::nwObject;
using System::Rendering::Renderer;

ClassDesc *GrinItem::CD;
ClassDesc *Component::CD;

// ---------------------------------------------------------------- GrinItem

// 0x39e6d0
GrinItem::GrinItem(const char *name) : Container(name)
{
    m_bVisible = true;
    m_bCheckingUID = false;
    m_ReadChildren.Clear();
    GrinItem::DoAddProperties();
}

// 0x39e79c
void *GrinItem::InstantiateClass()
{
    return new GrinItem("GrinItem");
}

// 0x2b332c
ClassDesc *GrinItem::GetCD()
{
    return CD;
}

// 0x3632d4
bool GrinItem::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357398
bool GrinItem::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x39e520
GrinItem::~GrinItem()
{
}

// 0x32e490: the class name
String GrinItem::GetDescription()
{
    return String(GetCD()->m_sName);
}

// 0x37e884
void GrinItem::OnPropertyChanged(nw_property *property)
{
    Container::OnPropertyChanged(property);
    if (property == &m_sCaption) {
        OnCaptionChanged();
    }
    if (property == &m_uidName) {
        CheckUniqueUID();
    }
}

// 0x2ef958: the children property is written as the number of children saved, then each one; a child that is not a
// GrinItem, or that is a part its widget made (BIT_NOT_SAVED), is left out
bool GrinItem::OnSerializingProperty(Stream *stream, nw_property *property)
{
    if (property != &m_pChildrenProp) {
        return false;
    }
    int count = GetChildren().m_nCount;
    int saved = 0;
    for (int i = 0; i < count; i++) {
        if (GetChildren()[i]->IsKindOf(CD) && !GetChildren()[i]->m_Bits.Get(BIT_NOT_SAVED)) {
            saved = saved + 1;
        }
    }
    stream->WriteInt32(saved);
    for (int i = 0; i < count; i++) {
        if (GetChildren()[i]->IsKindOf(CD) && !GetChildren()[i]->m_Bits.Get(BIT_NOT_SAVED)) {
            nwObject::Serialize(GetChildren()[i], stream);
        }
    }
    return true;
}

// 0x35faf0: the children read are kept until the whole item is read
bool GrinItem::OnDeserializingProperty(Stream *stream, nw_property *property)
{
    if (property != &m_pChildrenProp) {
        return false;
    }
    int count = stream->ReadInt32();
    m_ReadChildren.Clear();
    for (int i = 0; i < count; i++) {
        GrinItem *child = (GrinItem *)nwObject::Deserialize(stream);
        if (child != nullptr) {
            m_ReadChildren.Add(child);
        }
    }
    return true;
}

// 0x3494f0
void GrinItem::OnDeserialized()
{
    for (int i = 0; i < m_ReadChildren.m_nCount; i++) {
        m_ReadChildren[i]->SetParent(this);
    }
    m_ReadChildren.Clear();
}

// 0x3945d8
void GrinItem::DoAddProperties()
{
    nwObject::DoAddProperties();
    AddCategory("GrinItem");
    m_pChildrenProp.SetVisible(false);
    AddProperty("Children", "m_pChildrenProp", &m_pChildrenProp);
    AddProperty("Caption", "m_sCaption", &m_sCaption);
    AddProperty("ID", "m_uidName", &m_uidName);
}

// 0x37f910
void GrinItem::OnParentChanged(Container *oldParent)
{
    Container::OnParentChanged(oldParent);
    CheckUniqueUID();
}

// 0x2b6610
bool GrinItem::OnTouch(TouchOutputEvent *)
{
    return false;
}

// 0x2b6618
bool GrinItem::OnAccelerometer()
{
    return false;
}

// 0x37fd04: an item with no ID takes one made from its caption
void GrinItem::OnCaptionChanged()
{
    if (!m_uidName.IsSet()) {
        m_uidName.CreateFrom(m_sCaption.m_sValue.c_str());
    }
}

// 0x2b64ec: OnPrePaint runs first; an item it hid is not painted this time, but is shown again. The children that
// are GrinItems are painted after OnPaint, then OnPostPaint runs.
void GrinItem::Paint(Renderer *renderer, Appearance *appearance)
{
    if (!m_bVisible) {
        return;
    }
    OnPrePaint(renderer, appearance);
    bool visible = m_bVisible;
    m_bVisible = true;
    if (visible) {
        OnPaint(renderer, appearance);
        for (int i = 0; i < m_Children.m_nCount; i++) {
            if (m_Children[i]->IsKindOf(CD)) {
                ((GrinItem *)m_Children[i])->Paint(renderer, appearance);
            }
        }
    }
    OnPostPaint(renderer, appearance);
}

// 0x2b65dc
void GrinItem::OnPaint(Renderer *, Appearance *)
{
}

// 0x2b65e0
void GrinItem::OnPrePaint(Renderer *, Appearance *)
{
}

// 0x2b65e4
void GrinItem::OnPostPaint(Renderer *, Appearance *)
{
}

// 0x2b333c
void GrinItem::SetVisible(bool visible)
{
    m_bVisible = visible;
}

// 0x2b65e8
void GrinItem::Show(bool show)
{
    m_bVisible = show;
}

// 0x2b65f0
void GrinItem::Hide()
{
    m_bVisible = false;
}

// 0x2b65f8
bool GrinItem::IsVisible()
{
    return m_bVisible;
}

// 0x2b6600
bool GrinItem::PerformHitTest(const int &, const int &)
{
    return false;
}

// 0x2b6608
bool GrinItem::PerformHitTest(nwRectT<int> &)
{
    return false;
}

// 0x2bbddc: while visible and enabled, the first child that takes the touch, else the item's own OnTouch
bool GrinItem::DoTouchEvent(TouchOutputEvent *event)
{
    if (!m_bVisible || m_bEnabled.m_iValue == 0) {
        return false;
    }
    for (int i = 0; i < m_Children.m_nCount; i++) {
        if (m_Children[i]->IsKindOf(CD)) {
            bool handled = ((GrinItem *)m_Children[i])->DoTouchEvent(event);
            if (handled) {
                return handled;
            }
        }
    }
    return OnTouch(event);
}

// 0x2bbe9c: the item's own OnAccelerometer runs when no child takes it, and its result is not given back
bool GrinItem::DoAccelerometerEvent()
{
    if (m_bVisible && m_bEnabled.m_iValue != 0) {
        for (int i = 0; i < m_Children.m_nCount; i++) {
            if (m_Children[i]->IsKindOf(CD)) {
                bool handled = ((GrinItem *)m_Children[i])->DoAccelerometerEvent();
                if (handled) {
                    return handled;
                }
            }
        }
        OnAccelerometer();
    }
    return false;
}

// 0x2dc338: the item itself at a depth of 0 or more; a child at a depth above -2; then each child's children one
// level deeper
GrinItem *GrinItem::FindChildByName(const char *name, int depth)
{
    if (GetCaption().Equals(name) && depth >= 0) {
        return this;
    }
    for (int i = 0; i < m_Children.m_nCount; i++) {
        if (m_Children[i]->IsKindOf(CD)) {
            GrinItem *child = (GrinItem *)m_Children[i];
            if (child->GetCaption().Equals(name) && depth > -2) {
                return child;
            }
            GrinItem *found = child->FindChildByName(name, depth + 1);
            if (found != nullptr) {
                return found;
            }
        }
    }
    return nullptr;
}

// 0x2dc30c
StringUTF8 GrinItem::GetCaption()
{
    return StringUTF8(m_sCaption.m_sValue);
}

// 0x2f6828: OnCaptionChanged runs even when the caption is the same
void GrinItem::SetCaption(const StringUTF8 &caption)
{
    m_sCaption = caption;
    OnCaptionChanged();
}

// 0x37e6e8: an ID another child of the parent has gets a number after it, from the number of children up, until it is
// unique
void GrinItem::CheckUniqueUID()
{
    if (m_bCheckingUID || GetParent() == nullptr) {
        return;
    }
    if (m_uidName.c_str() == nullptr) {
        return;
    }
    m_bCheckingUID = true;
    String base(m_uidName.m_sValue);
    String id(base);
    Array<Container *> &children = GetParent()->GetChildren();
    int number = children.m_nCount;
    bool changed = false;
    for (;;) {
        int i = 0;
        for (; i < children.m_nCount; i++) {
            Container *child = children[i];
            if (child != this && id.Equals(child->m_uidName.m_sValue)) {
                break;
            }
        }
        if (i >= children.m_nCount) {
            break;
        }
        number = number + 1;
        id = base + number;
        changed = true;
    }
    if (changed) {
        m_uidName.Set(id.c_str());
    }
    m_bCheckingUID = false;
}

// 0x317f50: takes the other tree's properties; each of its children with the ID of one of this item's children is
// merged into that child, the others move here
void GrinItem::MergeTree(Container *other)
{
    int i = 0;
    CopyPropertiesFrom(other, nullptr);
    while (i < other->GetChildren().m_nCount) {
        Container *child = other->GetChildren()[i];
        const char *id = child->m_uidName.c_str();
        GrinItem *same;
        if (id == nullptr || *id == '\0' || (same = (GrinItem *)GetChildByID(id)) == nullptr) {
            child->SetParent(this);
        } else {
            i = i + 1;
            same->MergeTree(child);
        }
    }
}

// 0x2dc50c
void GrinItem::MoveUp()
{
    GetParent()->MoveChildUp(this);
}

// 0x2dc52c
void GrinItem::MoveDown()
{
    GetParent()->MoveChildDown(this);
}

// 0x346ec0: the item goes one place before where the other item ends up (at the start when that is first)
void GrinItem::MoveBefore(GrinItem *item)
{
    Container *parent = item->GetParent();
    int i = 0;
    for (;;) {
        if (i >= parent->GetChildren().m_nCount) {
            return;
        }
        if (parent->GetChildren()[i] == item) {
            break;
        }
        i++;
    }
    Container *self = this;
    parent->GetChildren().Remove(self);
    int index = -1;
    for (i = 0; i < parent->GetChildren().m_nCount; i++) {
        if (parent->GetChildren()[i] == item) {
            index = i;
            break;
        }
    }
    if (index == 0) {
        index = 1;
    }
    int at = index - 1;
    parent->GetChildren().Insert(at, self);
}

// 0x347abc: brought to the front when the other item is not a child of its parent
void GrinItem::MoveAfter(GrinItem *item)
{
    Container *parent = item->GetParent();
    int i = 0;
    for (;;) {
        if (i >= parent->GetChildren().m_nCount) {
            BringToFront();
            return;
        }
        if (parent->GetChildren()[i] == item) {
            break;
        }
        i++;
    }
    Container *self = this;
    parent->GetChildren().Remove(self);
    int index = -1;
    for (i = 0; i < parent->GetChildren().m_nCount; i++) {
        if (parent->GetChildren()[i] == item) {
            index = i;
            break;
        }
    }
    int at = index + 1;
    parent->GetChildren().Insert(at, self);
}

// 0x346fb4: in its parent's children and in its owner's items, before the first that is not a Component (at the very
// start when all are)
void GrinItem::MoveToBack()
{
    if (m_pParent != nullptr && m_pParent->GetChildren()[0] != this) {
        Container *self = this;
        m_pParent->GetChildren().Remove(self);
        int at = 0;
        for (int i = 0; i < m_pParent->GetChildren().m_nCount; i++) {
            if (!m_pParent->GetChildren()[i]->IsKindOf(Component::CD)) {
                at = i;
                break;
            }
        }
        m_pParent->GetChildren().Insert(at, self);
    }
    if (m_pOwner != nullptr && m_pOwner->GetSiblings()[0] != this) {
        Container *self = this;
        m_pOwner->GetSiblings().Remove(self);
        int at = 0;
        for (int i = 0; i < m_pOwner->GetSiblings().m_nCount; i++) {
            if (!m_pOwner->GetSiblings()[i]->IsKindOf(Component::CD)) {
                at = i;
                break;
            }
        }
        m_pOwner->GetSiblings().Insert(at, self);
    }
}

// 0x34789c: last in its parent's children, or else in its owner's items
void GrinItem::BringToFront()
{
    Container *self = this;
    Array<Container *> *list;
    if (m_pParent == nullptr) {
        if (m_pOwner == nullptr) {
            return;
        }
        list = &m_pOwner->GetSiblings();
    } else {
        list = &m_pParent->GetChildren();
    }
    if ((*list)[list->m_nCount - 1] == this) {
        return;
    }
    list->Remove(self);
    list->Add(self);
}

// ---------------------------------------------------------------- Component

// 0x39e330: named "Container"; the desktop owns it as a child
Component::Component() : Container("Container")
{
    SetParent(Desktop::m_pInstance);
}

// 0x39e394
void *Component::InstantiateClass()
{
    return new Component();
}

// 0x2b331c
ClassDesc *Component::GetCD()
{
    return CD;
}

// 0x363408
bool Component::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355320
bool Component::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x39e4cc
Component::~Component()
{
}

// 0x327dd8
String Component::GetDescription()
{
    return String("GRIN Component");
}

// 0x347898: the same as Container::SetParent
void Component::SetParent(Container *parent)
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

} }
