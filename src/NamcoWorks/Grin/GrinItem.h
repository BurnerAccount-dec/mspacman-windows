// NamcoWorks::Grin::GrinItem (libfmk.so, arm64): a Grin item that can be shown, painted and touched, with a caption
// and an ID unique among its parent's children. Its children are saved and read with it as one property.
#pragma once
#include "NamcoWorks/Grin/Container.h"
#include "NamcoWorksApi/Types/Rect.h"

class TouchOutputEvent;
namespace NamcoWorks { namespace System { namespace Rendering { class Renderer; } } }

namespace NamcoWorks { namespace Grin {

class Appearance;

class GrinItem : public Container
{
public:
    enum {
        BIT_NOT_SAVED = 61  // in m_Bits: a part its widget makes itself, left out when the children are saved
    };

    bool m_bVisible;                                            // 0x158: true
    bool m_bCheckingUID;                                        // 0x159: while CheckUniqueUID runs
    System::Reflection::nw_property m_pChildrenProp;            // 0x160: "Children", hidden; reads and writes the children
    System::Reflection::nw_property_stringUTF8 m_sCaption;      // 0x178: "Caption"
    NamcoWorksApi::Types::Array<GrinItem *> m_ReadChildren;    // 0x1a8: the children read, given to the item once it is read

    static System::Reflection::ClassDesc *CD;

    GrinItem(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~GrinItem() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    bool OnSerializingProperty(NamcoWorksApi::Streams::Stream *stream, System::Reflection::nw_property *property) override;
    bool OnDeserializingProperty(NamcoWorksApi::Streams::Stream *stream, System::Reflection::nw_property *property) override;
    void OnDeserialized() override;
    void DoAddProperties() override;
    void OnParentChanged(Container *oldParent) override;
    virtual bool OnTouch(TouchOutputEvent *event);                                                      // 0x0e0
    virtual bool OnAccelerometer();                                                                     // 0x0e8
    virtual void OnCaptionChanged();                                                                    // 0x0f0
    virtual void Paint(System::Rendering::Renderer *renderer, Appearance *appearance);                  // 0x0f8
    virtual void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance);                // 0x100
    virtual void OnPrePaint(System::Rendering::Renderer *renderer, Appearance *appearance);             // 0x108
    virtual void OnPostPaint(System::Rendering::Renderer *renderer, Appearance *appearance);            // 0x110
    virtual void SetVisible(bool visible);                                                              // 0x118
    virtual void Show(bool show);                                                                       // 0x120
    virtual void Hide();                                                                                // 0x128
    virtual bool IsVisible();                                                                           // 0x130
    virtual bool PerformHitTest(const int &x, const int &y);                                            // 0x138
    virtual bool PerformHitTest(NamcoWorksApi::Types::nwRectT<int> &rect);                              // 0x140
    virtual bool DoTouchEvent(TouchOutputEvent *event);                                                 // 0x148
    virtual bool DoAccelerometerEvent();                                                                // 0x150
    virtual GrinItem *FindChildByName(const char *name, int depth);                                     // 0x158

    NamcoWorksApi::Types::StringUTF8 GetCaption();
    void SetCaption(const NamcoWorksApi::Types::StringUTF8 &caption);
    void CheckUniqueUID();
    void MergeTree(Container *other);
    void MoveUp();
    void MoveDown();
    void MoveBefore(GrinItem *item);
    void MoveAfter(GrinItem *item);
    void MoveToBack();
    void BringToFront();
};

// An item that is not drawn, such as a timer: made as an item the desktop owns
class Component : public Container
{
public:
    static System::Reflection::ClassDesc *CD;

    Component();
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Component() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void SetParent(Container *parent) override;
};

} }
