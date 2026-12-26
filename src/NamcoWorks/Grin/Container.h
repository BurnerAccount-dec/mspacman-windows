// NamcoWorks::Grin::Container (libfmk.so, arm64): the base of the Grin user interface tree. An item has a parent,
// whose children list holds it, or an owner, whose siblings list holds it (an item with a parent has no owner).
// Both lists are updated each frame; an item marked destroyed is deleted by its parent's or owner's next update.
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorks/System/Events/EventHandlers.h"
#include "NamcoWorks/Grin/nwUID.h"
#include "NamcoWorksApi/Types/Bits.h"

namespace NamcoWorks { namespace Grin {

class Container : public System::Reflection::nwObject
{
public:
    NamcoWorksApi::Types::Array<Container *> m_Children;   // 0x010
    Container *m_pParent;                                   // 0x040
    NamcoWorksApi::Types::Array<Container *> m_Siblings;   // 0x048: the items this one owns
    Container *m_pOwner;                                    // 0x078
    bool m_bDestroyed;                                      // 0x080: set by Destroy()
    void *m_pUserData;                                      // 0x088
    System::Reflection::nw_property_bool m_bEnabled;        // 0x090: Yes; a disabled item is not updated
    nwUID m_uidName;                                        // 0x0c0: from the name given to the constructor
    NamcoWorksApi::Types::Bits m_Bits;                      // 0x110: 64 flags, all clear
    System::Events::EventHandlers m_OnDeleted;              // 0x128: called with the item when it is deleted

    static System::Reflection::ClassDesc *CD;

    Container(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Container() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    unsigned char GetOwnerProcess() override;
    virtual void OnParentChanged(Container *oldParent);                 // 0x080
    virtual void OnEnabled();                                           // 0x088
    virtual void SetParent(Container *parent);                          // 0x090
    virtual void OnItemAdded(Container *item);                          // 0x098
    virtual void OnItemRemoved(Container *item);                        // 0x0a0
    virtual int Update(long long ticks);                                // 0x0a8
    virtual int OnUpdate(long long ticks);                              // 0x0b0
    virtual void Enable(bool enable);                                   // 0x0b8
    virtual void OnDebugEnable();                                       // 0x0c0
    virtual void OnDebugDisable();                                      // 0x0c8
    virtual void DeleteAllChildren();                                   // 0x0d0
    virtual void FindChildByClass(System::Reflection::ClassDesc *desc, NamcoWorksApi::Types::Array<Container *> &found); // 0x0d8

    NamcoWorksApi::Types::Array<Container *> &GetChildren();
    NamcoWorksApi::Types::Array<Container *> &GetSiblings();
    Container *GetParent();
    Container *GetOwner();
    void SetOwner(Container *owner);
    void Destroy();
    void Disable();
    bool IsEnabled();
    void *GetUserData();
    void SetUserData(void *data);
    void MoveChildUp(Container *child);
    void MoveChildDown(Container *child);
    bool HasParent(Container *parent);
    Container *GetParentOfType(System::Reflection::ClassDesc *desc);
    Container *GetChildByID(const char *id);
    Container *FindChildByID(const char *id);
    static Container *SearchAllChildren(Container *item, const char *id);
    void AttachToProcess(void *process);
};

} }
