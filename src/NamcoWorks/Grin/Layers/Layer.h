// NamcoWorks::Grin::Layers::Layer (libfmk.so, arm64): one of the pictures a layered widget is drawn from (an image,
// a text, a sprite...). It has its own layout in its owner, a colour multiplied into what it draws, a blending mode and
// an angle; each kind of layer draws itself centred on its middle.
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorks/System/Events/EventHandlers.h"
#include "NamcoWorksApi/Types/Rect.h"

namespace NamcoWorks { namespace System { namespace Rendering { class Renderer; } } }

namespace NamcoWorks { namespace Grin {

class DynamicLayout;

namespace Layers {

class Layer : public System::Reflection::nwObject
{
public:
    System::Reflection::nw_property_int m_iPositionX;       // 0x010: "Left"; setting a position property sets the layout
    System::Reflection::nw_property_int m_iPositionY;       // 0x028: "Top"
    System::Reflection::nw_property_int m_iPositionWidth;   // 0x040: "Width"
    System::Reflection::nw_property_int m_iPositionHeight;  // 0x058: "Height"
    System::Reflection::nw_property_string m_sName;         // 0x070: "Layer"
    NamcoWorksApi::Types::nwRectT<int> m_Layout;            // 0x0b8
    System::Reflection::nw_property_float m_fLayoutAngle;   // 0x0c8: degrees
    System::Reflection::nw_property_enum m_ePaintBlending;  // 0x0e0: None, Alpha (the default), Additive, Additive Alpha, Subtract, Modulate, Modulate Alpha (1 to 7)
    System::Reflection::nw_property_color m_color;          // 0x108: white
    System::Reflection::nw_property_bool m_bClientAreaPaint;    // 0x120: "Clip to client area", Yes
    System::Reflection::nwObject *m_pOwner;                 // 0x148: the widget the layer is in
    System::Reflection::nw_property_object m_pDynamicLayout;    // 0x150
    bool m_bUpdate;                                         // 0x180: UpdateSpecific runs each frame
    bool m_bVisible;                                        // 0x181
    System::Events::EventHandlers m_OnPropertyChanged;      // 0x188: called with the property

    static System::Reflection::ClassDesc *CD;

    Layer();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Layer() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void OnPropertyChanged(System::Reflection::nw_property *property) override;
    void DoAddProperties() override;
    virtual void UpdateSize() = 0;                                                      // 0x080
    virtual void UpdateSpecific(long long ticks) = 0;                                   // 0x088
    virtual void PaintSpecific(System::Rendering::Renderer *renderer, const int &x, const int &y, const int &width,
                               const int &height) = 0;                                  // 0x090
    virtual void OnUpdate(long long ticks);                                             // 0x098

    void Paint(System::Rendering::Renderer *renderer);
    int GetPosX();
    int GetPosY();
    int GetWidth();
    int GetHeight();
    NamcoWorksApi::Types::nwRectT<int> GetLayout();
    void SetPos(int x, int y);
    void SetSize(int width, int height);
    void SetLayout(int x, int y, int width, int height);
    void SetLayout(const NamcoWorksApi::Types::nwRectT<int> &layout);
    void SetLayout(System::Reflection::nwObject *widget);
    void SetLayoutAngle(float angle);
    System::Reflection::nwObject *GetOwner();
    void SetOwner(System::Reflection::nwObject *owner);
    void EnableUpdate(bool update);
    void SetVisible(bool visible);
    bool IsVisible();
    bool GetClientAreaPaint();
    void SetClientAreaPaint(bool clip);
    NamcoWorksApi::Types::Color GetColor();
    void SetColor(NamcoWorksApi::Types::Color color);
    void SetBlendingMode(int mode);
    void SetName(const char *name);
    NamcoWorksApi::Types::String GetName() const;
    DynamicLayout *CreateDynamicLayout();
    DynamicLayout *GetDynamicLayout(bool existing);
    void AttachDynamicLayout(const DynamicLayout *layout);
    void ReattachDynamicLayout();
    void DestroyDynamicLayout();
    void SetDynamicLayoutUpdate();
    void UpdateDynamicLayoutObjectSize(int width, int height);
    void ApplyDynamicLayout();
};

} } }
