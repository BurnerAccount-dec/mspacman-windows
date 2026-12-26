// NamcoWorks::Grin::Layers::Layer, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Layers/Layer.h"
#include "NamcoWorks/Grin/DynamicLayout.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/System/Rendering/Renderer.h"

namespace NamcoWorks { namespace Grin { namespace Layers {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;
using System::Reflection::nwObject;
using System::Rendering::Renderer;

ClassDesc *Layer::CD;

// 0x394c50
Layer::Layer()
{
    m_Layout.bottom = 0;
    m_Layout.right = 0;
    m_Layout.top = 0;
    m_Layout.left = 0;
    m_ePaintBlending.SetItemNames("None;Alpha;Additive;Additive Alpha;Subtract;Modulate;Modulate Alpha");
    int v1 = 1, v2 = 2, v3 = 3, v4 = 4, v5 = 5, v6 = 6, v7 = 7;
    m_ePaintBlending.SetItemValues(v1, v2, v3, v4, v5, v6, v7);
    m_ePaintBlending = 2;
    m_Layout.left = 0;
    m_Layout.top = 0;
    m_Layout.right = 0;
    m_Layout.bottom = 0;
    m_fLayoutAngle = 0.0f;
    m_sName = "Layer";
    m_color = Color(Color::WHITE);
    m_pOwner = nullptr;
    m_pDynamicLayout.m_pObject = nullptr;
    m_bUpdate = true;
    m_bVisible = true;
    m_bClientAreaPaint = true;
    Layer::DoAddProperties();
}

// 0x2b3414
ClassDesc *Layer::GetCD()
{
    return CD;
}

// 0x3630ac
bool Layer::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358c28
bool Layer::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x380618
Layer::~Layer()
{
    if (m_pDynamicLayout.m_pObject != nullptr) {
        delete m_pDynamicLayout.m_pObject;
        m_pDynamicLayout.m_pObject = nullptr;
    }
}

// 0x327fb8
String Layer::GetDescription()
{
    return String("none");
}

// 0x390d30: a change of a position property sets the layout from all four (and has the owner, if layered, fit itself
// to its layers again); the handlers are told of every change
void Layer::OnPropertyChanged(nw_property *property)
{
    if (property == &m_iPositionX || property == &m_iPositionY || property == &m_iPositionWidth || property == &m_iPositionHeight) {
        SetLayout((int)m_iPositionX, (int)m_iPositionY, (int)m_iPositionWidth, (int)m_iPositionHeight);
        LayeredWidget *owner = (LayeredWidget *)GetOwner();
        if (owner != nullptr && owner->IsKindOf(LayeredWidget::CD)) {
            owner->SetToDoAutosizeToLayers();
        }
    }
    m_OnPropertyChanged.DoHandle(property);
}

// 0x394b00
void Layer::DoAddProperties()
{
    nwObject::DoAddProperties();
    AddProperty("Name", "m_sName", &m_sName);
    AddCategory("Paint");
    AddProperty("Blend mode", "m_ePaintBlending", &m_ePaintBlending);
    AddProperty("Color", "m_color", &m_color);
    AddProperty("Clip to client area", "m_bClientAreaPaint", &m_bClientAreaPaint);
    AddCategory("Layout");
    AddProperty("Dynamic layout", "m_pDynamicLayout", &m_pDynamicLayout);
    AddProperty("Left", "m_iPositionX", &m_iPositionX);
    AddProperty("Top", "m_iPositionY", &m_iPositionY);
    AddProperty("Width", "m_iPositionWidth", &m_iPositionWidth);
    AddProperty("Height", "m_iPositionHeight", &m_iPositionHeight);
    AddProperty("Angle", "m_fLayoutAngle", &m_fLayoutAngle);
}

// 0x2ba884
void Layer::OnUpdate(long long ticks)
{
    if (m_bUpdate) {
        UpdateSpecific(ticks);
    }
}

// 0x392748: the layer's colour multiplies the renderer's (when it is not white), its blending mode is set when it is not
// Alpha, and the layer draws itself centred on its middle, turned by its angle
void Layer::Paint(Renderer *renderer)
{
    if (!m_bVisible) {
        return;
    }
    ApplyDynamicLayout();
    renderer->PushColor();
    if (!m_color.m_Value.IsWhite()) {
        Color color(renderer->m_Color);
        Color product = color * m_color.m_Value;
        color = product;
        renderer->SetColor(color);
    }
    if (m_ePaintBlending.m_iValue != 2) {
        renderer->Fence();
        renderer->SetBlendFunc((System::Rendering::BlendFunc_t)m_ePaintBlending.m_iValue, (System::Rendering::BlendFunc_t)0);
    }
    renderer->PushRasterPos();
    renderer->PushRasterAngle();
    float angle = (float)m_fLayoutAngle;
    renderer->SetRasterAngle(angle);
    renderer->OffsetRasterPos(m_Layout.left + (m_Layout.right - m_Layout.left) / 2, m_Layout.top + (m_Layout.bottom - m_Layout.top) / 2);
    int width = m_Layout.right - m_Layout.left;
    int x = -(width / 2);
    int height = m_Layout.bottom - m_Layout.top;
    int y = -(height / 2);
    PaintSpecific(renderer, x, y, width, height);
    renderer->PopRasterAngle();
    renderer->PopRasterPos();
    if (m_ePaintBlending.m_iValue != 2) {
        renderer->Fence();
        renderer->SetBlendFunc((System::Rendering::BlendFunc_t)2, (System::Rendering::BlendFunc_t)0);
    }
    renderer->PopColor();
}

// 0x2dcfac
int Layer::GetPosX()
{
    return m_Layout.left;
}

// 0x2dcfb4
int Layer::GetPosY()
{
    return m_Layout.top;
}

// 0x2dcfbc
int Layer::GetWidth()
{
    return m_Layout.right - m_Layout.left;
}

// 0x2dcfcc
int Layer::GetHeight()
{
    return m_Layout.bottom - m_Layout.top;
}

// 0x318868
nwRectT<int> Layer::GetLayout()
{
    nwRectT<int> layout;
    layout.Set(m_Layout);
    return layout;
}

// 0x38f384
void Layer::SetPos(int x, int y)
{
    int top = y;
    m_Layout.MoveTo(x, top);
    SetDynamicLayoutUpdate();
}

// 0x38f434
void Layer::SetSize(int width, int height)
{
    m_Layout.right = m_Layout.left + width;
    m_Layout.bottom = m_Layout.top + height;
    UpdateDynamicLayoutObjectSize(width, height);
    SetDynamicLayoutUpdate();
}

// 0x390c24: the position properties are not changed
void Layer::SetLayout(int x, int y, int width, int height)
{
    m_Layout.left = x;
    m_Layout.top = y;
    m_Layout.right = x + width;
    m_Layout.bottom = y + height;
    UpdateDynamicLayoutObjectSize(width, height);
    SetDynamicLayoutUpdate();
}

// 0x39154c
void Layer::SetLayout(const nwRectT<int> &layout)
{
    m_Layout.Set(layout);
    UpdateDynamicLayoutObjectSize(layout.right - layout.left, layout.bottom - layout.top);
    SetDynamicLayoutUpdate();
}

// 0x390d0c: the widget's size, from 0, 0
void Layer::SetLayout(nwObject *widget)
{
    Widget *w = (Widget *)widget;
    SetLayout(0, 0, w->m_Layout.right - w->m_Layout.left, w->m_Layout.bottom - w->m_Layout.top);
}

// 0x38f3b8
void Layer::SetLayoutAngle(float angle)
{
    m_fLayoutAngle = angle;
    SetDynamicLayoutUpdate();
}

// 0x2dcfdc
nwObject *Layer::GetOwner()
{
    return m_pOwner;
}

// 0x390638: a layer with an empty layout takes its new owner's size
void Layer::SetOwner(nwObject *owner)
{
    if (m_pOwner == owner) {
        return;
    }
    m_pOwner = owner;
    if (m_Layout.left == 0 && m_Layout.top == 0 && m_Layout.right == 0 && m_Layout.bottom == 0) {
        Widget *w = (Widget *)owner;
        SetSize(w->m_Layout.right - w->m_Layout.left, w->m_Layout.bottom - w->m_Layout.top);
    }
    SetDynamicLayoutUpdate();
}

// 0x2de078
void Layer::EnableUpdate(bool update)
{
    m_bUpdate = update;
}

// 0x2de080
void Layer::SetVisible(bool visible)
{
    m_bVisible = visible;
}

// 0x2de088
bool Layer::IsVisible()
{
    return m_bVisible;
}

// 0x2de090
bool Layer::GetClientAreaPaint()
{
    return m_bClientAreaPaint.m_iValue != 0;
}

// 0x2f6588
void Layer::SetClientAreaPaint(bool clip)
{
    m_bClientAreaPaint = clip;
}

// 0x2f6cc4
Color Layer::GetColor()
{
    return (Color)m_color;
}

// 0x2f6db8
void Layer::SetColor(Color color)
{
    m_color = Color(color);
}

// 0x322938
void Layer::SetBlendingMode(int mode)
{
    m_ePaintBlending = mode;
}

// 0x32b95c
void Layer::SetName(const char *name)
{
    m_sName = name;
}

// 0x32e760
String Layer::GetName() const
{
    return String(m_sName.m_sValue);
}

// 0x38f15c
DynamicLayout *Layer::CreateDynamicLayout()
{
    DynamicLayout *layout = (DynamicLayout *)m_pDynamicLayout.m_pObject;
    if (layout == nullptr) {
        layout = new DynamicLayout();
        AttachDynamicLayout(layout);
    }
    return layout;
}

// 0x38f1bc: made when asked for and there is none, unless only an existing one is wanted
DynamicLayout *Layer::GetDynamicLayout(bool existing)
{
    if (!existing && m_pDynamicLayout.m_pObject == nullptr) {
        CreateDynamicLayout();
    }
    return (DynamicLayout *)m_pDynamicLayout.m_pObject;
}

// 0x38f1ec: the layer owns it from then on
void Layer::AttachDynamicLayout(const DynamicLayout *layout)
{
    m_pDynamicLayout.m_pObject = (nwObject *)layout;
    m_pDynamicLayout.m_pObjectClass = DynamicLayout::CD;
    m_pDynamicLayout.m_bOwnsObject = true;
    GetDynamicLayout(false)->AttachTo(this);
}

// 0x38f22c
void Layer::ReattachDynamicLayout()
{
    if (GetDynamicLayout(true) != nullptr) {
        AttachDynamicLayout(GetDynamicLayout(false));
    }
}

// 0x2de044
void Layer::DestroyDynamicLayout()
{
    if (m_pDynamicLayout.m_pObject != nullptr) {
        delete m_pDynamicLayout.m_pObject;
        m_pDynamicLayout.m_pObject = nullptr;
    }
}

// 0x38f270
void Layer::SetDynamicLayoutUpdate()
{
    if (GetDynamicLayout(true) != nullptr) {
        GetDynamicLayout(false)->SetDirty();
    }
}

// 0x38f3dc
void Layer::UpdateDynamicLayoutObjectSize(int width, int height)
{
    if (GetDynamicLayout(true) != nullptr) {
        GetDynamicLayout(false)->UpdateAttachedObjectSize(width, height);
    }
}

// 0x39270c
void Layer::ApplyDynamicLayout()
{
    if (GetDynamicLayout(true) != nullptr) {
        GetDynamicLayout(false)->UpdateLayout();
    }
}

} } }
